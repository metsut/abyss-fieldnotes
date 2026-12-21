#include "SeedShrapnelProjectile.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Kismet/GameplayStatics.h"
#include "EnemyCharacter.h"
#include "SeedOfCorruptionComponent.h"

ASeedShrapnelProjectile::ASeedShrapnelProjectile()
{
	PrimaryActorTick.bCanEverTick = true;

	CollisionSphere = CreateDefaultSubobject<USphereComponent>(TEXT("CollisionSphere"));
	RootComponent = CollisionSphere;
	CollisionSphere->InitSphereRadius(35.0f);
	CollisionSphere->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	ShrapnelMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ShrapnelMesh"));
	ShrapnelMesh->SetupAttachment(RootComponent);
	ShrapnelMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void ASeedShrapnelProjectile::BeginPlay()
{
	Super::BeginPlay();
	CollisionSphere->OnComponentBeginOverlap.AddDynamic(this, &ASeedShrapnelProjectile::OnMainSeedOverlap);
}

void ASeedShrapnelProjectile::InitShrapnel(AActor* InInstigatorActor, AActor* InTargetActor, float InDamage, float InSpeed)
{
	bIsMainSeed = false;
	InstigatorActor = InInstigatorActor;
	TargetActor = InTargetActor;
	Damage = InDamage;
	FlightSpeed = InSpeed;


	CollisionSphere->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void ASeedShrapnelProjectile::InitMainSeed(
	AActor* InInstigatorActor,
	FVector ThrowDirection,
	float InFlightSpeed,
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
	bIsMainSeed = true;
	InstigatorActor = InInstigatorActor;
	FreeFlightDirection = ThrowDirection.GetSafeNormal();
	FlightSpeed = InFlightSpeed;
	InitialDamage = InInitialDamage;
	BaseExplosionDamage = InBaseExplosionDamage;
	AccumulatedDamagePercent = InAccumulatedDamagePercent;
	Duration = InDuration;
	ExplosionRadius = InExplosionRadius;
	SecondaryDamage = InSecondaryDamage;
	MaxSecondaryTargets = InMaxSecondaryTargets;
	ShrapnelSpeed = InShrapnelSpeed;
	ShrapnelClass = InShrapnelClass;
	AttachVFX = InAttachVFX;
	ExplosionVFX = InExplosionVFX;

	
	SetActorScale3D(GetActorScale3D() * 1.5f);
	CollisionSphere->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
	CollisionSphere->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	SetLifeSpan(4.0f); 
}

void ASeedShrapnelProjectile::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	
	if (ShrapnelMesh)
	{
		ShrapnelMesh->AddLocalRotation(SpinRate * DeltaTime);
	}

	
	if (bIsMainSeed)
	{
		if (bIsAttached)
		{
			
			if (!TargetActor || !IsValid(TargetActor))
			{
				Destroy();
			}
			return;
		}

		
		SetActorLocation(GetActorLocation() + (FreeFlightDirection * FlightSpeed * DeltaTime));
		return;
	}


	if (bHasHit) return;

	if (!TargetActor || !IsValid(TargetActor))
	{
		Destroy();
		return;
	}

	FVector TargetLocation = TargetActor->GetActorLocation() + FVector(0.0f, 0.0f, 60.0f);
	FVector CurrentLocation = GetActorLocation();
	FVector ToTarget = TargetLocation - CurrentLocation;
	float Distance = ToTarget.Size();
	float StepDistance = FlightSpeed * DeltaTime;

	if (Distance <= FMath::Max(35.0f, StepDistance))
	{
		HitShrapnelTarget();
		return;
	}

	FVector Direction = ToTarget / Distance;
	SetActorLocation(CurrentLocation + (Direction * StepDistance));
	SetActorRotation(Direction.Rotation());
}

void ASeedShrapnelProjectile::HitShrapnelTarget()
{
	bHasHit = true;

	if (TargetActor && IsValid(TargetActor))
	{
		AController* InstigatorCtrl = InstigatorActor ? InstigatorActor->GetInstigatorController() : nullptr;
		UGameplayStatics::ApplyDamage(TargetActor, Damage, InstigatorCtrl, InstigatorActor, UDamageType::StaticClass());
	}

	Destroy();
}

void ASeedShrapnelProjectile::OnMainSeedOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (!bIsMainSeed || bIsAttached || !OtherActor || OtherActor == this || OtherActor == InstigatorActor) return;

	if (AEnemyCharacter* Enemy = Cast<AEnemyCharacter>(OtherActor))
	{
		if (Enemy->FindComponentByClass<USeedOfCorruptionComponent>())
		{
			Destroy();
			return;
		}

		
		bIsAttached = true;
		TargetActor = Enemy;
		CollisionSphere->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		SetLifeSpan(Duration);

		AttachToActor(Enemy, FAttachmentTransformRules::SnapToTargetNotIncludingScale);
		SetActorRelativeLocation(FVector(0.0f, 0.0f, 110.0f));

		
		USeedOfCorruptionComponent* NewSeed = NewObject<USeedOfCorruptionComponent>(Enemy);
		if (NewSeed)
		{
			NewSeed->RegisterComponent();
			NewSeed->InitializeSeed(
				InstigatorActor,
				InitialDamage,
				BaseExplosionDamage,
				AccumulatedDamagePercent,
				Duration,
				ExplosionRadius,
				SecondaryDamage,
				MaxSecondaryTargets,
				ShrapnelSpeed,
				ShrapnelClass,
				AttachVFX,
				ExplosionVFX
			);
		}
	}
	else if (OtherComp && OtherComp->GetCollisionObjectType() == ECC_WorldStatic)
	{
		
		Destroy();
	}
}
