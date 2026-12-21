#include "SeedOfCorruptionComponent.h"
#include "SeedShrapnelProjectile.h"
#include "EnemyCharacter.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraComponent.h"
#include "Engine/OverlapResult.h"

USeedOfCorruptionComponent::USeedOfCorruptionComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void USeedOfCorruptionComponent::InitializeSeed(
	AActor* InInstigatorActor,
	float InInitialDamage,
	float InBaseExplosionDamage,
	float InAccumulatedDamagePercent,
	float InDuration,
	float InExplosionRadius,
	float InSecondaryDamage,
	int32 InMaxSecondaryTargets,
	float InShrapnelSpeed,
	TSubclassOf<ASeedShrapnelProjectile> InShrapnelClass,
	UNiagaraSystem* InAttachVFX,
	UNiagaraSystem* InExplosionVFX)
{
	InstigatorActor = InInstigatorActor;
	BaseExplosionDamage = InBaseExplosionDamage;
	AccumulatedDamagePercent = InAccumulatedDamagePercent;
	ExplosionRadius = InExplosionRadius;
	SecondaryDamage = InSecondaryDamage;
	MaxSecondaryTargets = InMaxSecondaryTargets;
	ShrapnelSpeed = InShrapnelSpeed;
	ShrapnelClass = InShrapnelClass;
	ExplosionVFX = InExplosionVFX;

	AActor* OwnerEnemy = GetOwner();
	if (!OwnerEnemy)
	{
		DestroyComponent();
		return;
	}

	OwnerEnemy->OnTakeAnyDamage.AddDynamic(this, &USeedOfCorruptionComponent::OnOwnerTakeAnyDamage);

	if (InAttachVFX)
	{
		ActiveAttachVFXComponent = UNiagaraFunctionLibrary::SpawnSystemAttached(
			InAttachVFX,
			OwnerEnemy->GetRootComponent(),
			NAME_None,
			FVector(0.0f, 0.0f, 50.0f),
			FRotator::ZeroRotator,
			EAttachLocation::KeepRelativeOffset,
			true
		);
	}

	if (InInitialDamage > 0.0f)
	{
		AController* InstigatorCtrl = InstigatorActor ? InstigatorActor->GetInstigatorController() : nullptr;
		UGameplayStatics::ApplyDamage(OwnerEnemy, InInitialDamage, InstigatorCtrl, InstigatorActor, UDamageType::StaticClass());
	}

	GetWorld()->GetTimerManager().SetTimer(DetonationTimerHandle, this, &USeedOfCorruptionComponent::Detonate, InDuration, false);
}

void USeedOfCorruptionComponent::OnOwnerTakeAnyDamage(AActor* DamagedActor, float Damage, const UDamageType* DamageType, AController* InstigatedBy, AActor* DamageCauser)
{
	if (bHasExploded || Damage <= 0.0f) return;
	AccumulatedDamage += Damage * AccumulatedDamagePercent;
}

void USeedOfCorruptionComponent::Detonate()
{
	if (bHasExploded) return;
	bHasExploded = true;

	AActor* OwnerEnemy = GetOwner();
	if (!OwnerEnemy)
	{
		DestroyComponent();
		return;
	}

	OwnerEnemy->OnTakeAnyDamage.RemoveDynamic(this, &USeedOfCorruptionComponent::OnOwnerTakeAnyDamage);

	if (ActiveAttachVFXComponent)
	{
		ActiveAttachVFXComponent->DestroyComponent();
	}

	FVector ExplosionLocation = OwnerEnemy->GetActorLocation() + FVector(0.0f, 0.0f, 50.0f);
	AController* InstigatorCtrl = InstigatorActor ? InstigatorActor->GetInstigatorController() : nullptr;

	if (ExplosionVFX)
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(GetWorld(), ExplosionVFX, ExplosionLocation, FRotator::ZeroRotator);
	}

	
	float TotalPrimaryDamage = BaseExplosionDamage + AccumulatedDamage;
	UGameplayStatics::ApplyDamage(OwnerEnemy, TotalPrimaryDamage, InstigatorCtrl, InstigatorActor, UDamageType::StaticClass());

	
	TArray<FOverlapResult> OverlapResults;
	FCollisionQueryParams QueryParams;
	QueryParams.AddIgnoredActor(OwnerEnemy);
	if (InstigatorActor) QueryParams.AddIgnoredActor(InstigatorActor);

	FCollisionObjectQueryParams ObjectQueryParams;
	ObjectQueryParams.AddObjectTypesToQuery(ECC_Pawn);

	bool bHit = GetWorld()->OverlapMultiByObjectType(
		OverlapResults,
		ExplosionLocation,
		FQuat::Identity,
		ObjectQueryParams,
		FCollisionShape::MakeSphere(ExplosionRadius),
		QueryParams
	);

	if (bHit)
	{
		TArray<AEnemyCharacter*> NearbyEnemies;
		for (const FOverlapResult& Result : OverlapResults)
		{
			if (AEnemyCharacter* Enemy = Cast<AEnemyCharacter>(Result.GetActor()))
			{
				NearbyEnemies.AddUnique(Enemy);
			}
		}

		
		NearbyEnemies.Sort([ExplosionLocation](const AEnemyCharacter& A, const AEnemyCharacter& B)
			{
				return FVector::DistSquared(A.GetActorLocation(), ExplosionLocation) < FVector::DistSquared(B.GetActorLocation(), ExplosionLocation);
			});

		
		int32 HitCount = FMath::Min(NearbyEnemies.Num(), MaxSecondaryTargets);
		for (int32 i = 0; i < HitCount; ++i)
		{
			AEnemyCharacter* TargetEnemy = NearbyEnemies[i];
			if (!TargetEnemy) continue;

			if (ShrapnelClass)
			{
				
				FActorSpawnParameters SpawnParams;
				SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

				FRotator InitialRot = (TargetEnemy->GetActorLocation() - ExplosionLocation).Rotation();
				ASeedShrapnelProjectile* Shrapnel = GetWorld()->SpawnActor<ASeedShrapnelProjectile>(
					ShrapnelClass,
					ExplosionLocation,
					InitialRot,
					SpawnParams
				);

				if (Shrapnel)
				{
					Shrapnel->InitShrapnel(InstigatorActor, TargetEnemy, SecondaryDamage, ShrapnelSpeed);
				}
			}
			else
			{
				
				UGameplayStatics::ApplyDamage(TargetEnemy, SecondaryDamage, InstigatorCtrl, InstigatorActor, UDamageType::StaticClass());
			}
		}
	}

	DestroyComponent();
}

void USeedOfCorruptionComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (GetWorld())
	{
		GetWorld()->GetTimerManager().ClearTimer(DetonationTimerHandle);
	}
	if (ActiveAttachVFXComponent)
	{
		ActiveAttachVFXComponent->DestroyComponent();
	}
	Super::EndPlay(EndPlayReason);
}
