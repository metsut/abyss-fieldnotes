#include "SkillManager.h"
#include "EnemyCharacter.h"
#include "ABoomerangP.h"
#include "SeedOfCorruptionComponent.h"
#include "SeedShrapnelProjectile.h"
#include "Camera/CameraComponent.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraFunctionLibrary.h"
#include "Engine/OverlapResult.h"

USkillManager::USkillManager()
{
	PrimaryComponentTick.bCanEverTick = false;
}

//global cooldown
void USkillManager::TriggerGlobalCooldown()
{
	if (GlobalCooldownDuration <= 0.0f) return;

	bIsOnGlobalCooldown = true;
	GetWorld()->GetTimerManager().SetTimer(
		GlobalCooldownTimerHandle,
		this,
		&USkillManager::ResetGlobalCooldown,
		GlobalCooldownDuration,
		false
	);
	OnGlobalCooldownStarted.Broadcast(GlobalCooldownDuration);
}

void USkillManager::ResetGlobalCooldown()
{
	bIsOnGlobalCooldown = false;
}

float USkillManager::GetGlobalRemainingCooldown() const
{
	if (!bIsOnGlobalCooldown || !GetWorld()) return 0.0f;
	return GetWorld()->GetTimerManager().GetTimerRemaining(GlobalCooldownTimerHandle);
}

//  Конус
void USkillManager::ActivateConeSkill()
{
	if (!bCanUseCone || bIsOnGlobalCooldown) return;

	AActor* OwnerActor = GetOwner();
	if (!OwnerActor) return;

	bCanUseCone = false;
	TriggerGlobalCooldown();

	GetWorld()->GetTimerManager().SetTimer(ConeTimerHandle, this, &USkillManager::ResetConeCooldown, ConeCooldown, false);
	OnConeSkillActivated.Broadcast(ConeCooldown);

	FVector OriginLocation = OwnerActor->GetActorLocation();
	FVector ForwardDirection = OwnerActor->GetActorForwardVector();
	FRotator SpawnRotation = OwnerActor->GetActorRotation();

	if (UCameraComponent* CameraComp = OwnerActor->FindComponentByClass<UCameraComponent>())
	{
		OriginLocation = CameraComp->GetComponentLocation();
		ForwardDirection = CameraComp->GetForwardVector();
		SpawnRotation = CameraComp->GetComponentRotation();
	}

	if (ConeWaveEffect)
	{
		FVector EffectLocation = OriginLocation + (ForwardDirection * 60.0f);
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(GetWorld(), ConeWaveEffect, EffectLocation, SpawnRotation);
	}

	TArray<FOverlapResult> OverlapResults;
	FCollisionQueryParams QueryParams;
	QueryParams.AddIgnoredActor(OwnerActor);

	FCollisionObjectQueryParams ObjectQueryParams;
	ObjectQueryParams.AddObjectTypesToQuery(ECC_Pawn);

	bool bHit = GetWorld()->OverlapMultiByObjectType(
		OverlapResults,
		OriginLocation,
		FQuat::Identity,
		ObjectQueryParams,
		FCollisionShape::MakeSphere(ConeRange),
		QueryParams
	);

	if (!bHit) return;

	const float HalfAngleRad = FMath::DegreesToRadians(ConeAngleDegrees * 0.5f);
	const float CosThreshold = FMath::Cos(HalfAngleRad);
	AController* InstigatorController = OwnerActor->GetInstigatorController();

	TSet<AActor*> ProcessedActors;

	for (const FOverlapResult& Result : OverlapResults)
	{
		AActor* HitActor = Result.GetActor();
		if (!HitActor || ProcessedActors.Contains(HitActor)) continue;
		ProcessedActors.Add(HitActor);

		FVector ToTarget = HitActor->GetActorLocation() - OriginLocation;
		float Distance = ToTarget.Size();
		if (Distance <= KINDA_SMALL_NUMBER) continue;

		FVector DirectionToTarget = ToTarget / Distance;

		if (FVector::DotProduct(ForwardDirection, DirectionToTarget) >= CosThreshold)
		{
			float ProximityAlpha = 1.0f - FMath::Clamp(Distance / ConeRange, 0.0f, 1.0f);
			float CurrentKnockbackForce = FMath::Lerp(MinKnockbackForce, MaxKnockbackForce, ProximityAlpha);

			if (AEnemyCharacter* Enemy = Cast<AEnemyCharacter>(HitActor))
			{
				FVector HorizontalDir = FVector(DirectionToTarget.X, DirectionToTarget.Y, 0.0f).GetSafeNormal();
				FVector LaunchVelocity = (HorizontalDir * CurrentKnockbackForce) + FVector(0.0f, 0.0f, UpwardKnockbackBoost);
				Enemy->ApplyKnockback(LaunchVelocity, EnemyStunDuration);
			}

			UGameplayStatics::ApplyDamage(HitActor, ConeDamage, InstigatorController, OwnerActor, UDamageType::StaticClass());
		}
	}
}

void USkillManager::ResetConeCooldown()
{
	bCanUseCone = true;
}

float USkillManager::GetConeRemainingCooldown() const
{
	if (bCanUseCone || !GetWorld()) return 0.0f;
	return GetWorld()->GetTimerManager().GetTimerRemaining(ConeTimerHandle);
}

// бумеранг
void USkillManager::ThrowBoomerang()
{
	if (!bCanUseBoomerang || bIsOnGlobalCooldown || !BoomerangClass) return;

	AActor* OwnerActor = GetOwner();
	if (!OwnerActor) return;

	bCanUseBoomerang = false;
	TriggerGlobalCooldown();

	GetWorld()->GetTimerManager().SetTimer(BoomerangTimerHandle, this, &USkillManager::ResetBoomerangCooldown, BoomerangCooldown, false);
	OnBoomerangActivated.Broadcast(BoomerangCooldown);

	FVector SpawnLocation = OwnerActor->GetActorLocation() + (OwnerActor->GetActorForwardVector() * 150.0f);
	FVector ThrowDirection = OwnerActor->GetActorForwardVector();
	FRotator SpawnRotation = OwnerActor->GetActorRotation();

	if (UCameraComponent* CameraComp = OwnerActor->FindComponentByClass<UCameraComponent>())
	{
		ThrowDirection = CameraComp->GetForwardVector();
		SpawnLocation = CameraComp->GetComponentLocation() + (ThrowDirection * 150.0f);
		SpawnRotation = CameraComp->GetComponentRotation();
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = OwnerActor;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	AABoomerangP* SpawnedBoomerang = GetWorld()->SpawnActor<AABoomerangP>(
		BoomerangClass,
		SpawnLocation,
		SpawnRotation,
		SpawnParams
	);

	if (SpawnedBoomerang)
	{
		SpawnedBoomerang->InitBoomerang(OwnerActor, ThrowDirection, BoomerangDamage, BoomerangMaxDistance, BoomerangSpeed);
	}
}

void USkillManager::ResetBoomerangCooldown()
{
	bCanUseBoomerang = true;
}

float USkillManager::GetBoomerangRemainingCooldown() const
{
	if (bCanUseBoomerang || !GetWorld()) return 0.0f;
	return GetWorld()->GetTimerManager().GetTimerRemaining(BoomerangTimerHandle);
}

//семя порчи
void USkillManager::CastCorruptionSeed()
{
	if (!bCanUseSeed || bIsOnGlobalCooldown || !SeedShrapnelClass) return;

	AActor* OwnerActor = GetOwner();
	if (!OwnerActor) return;

	bCanUseSeed = false;
	TriggerGlobalCooldown();

	GetWorld()->GetTimerManager().SetTimer(SeedTimerHandle, this, &USkillManager::ResetSeedCooldown, SeedCooldown, false);
	OnSeedSkillActivated.Broadcast(SeedCooldown);

	FVector SpawnLocation = OwnerActor->GetActorLocation() + (OwnerActor->GetActorForwardVector() * 120.0f);
	FVector ThrowDir = OwnerActor->GetActorForwardVector();
	FRotator SpawnRotation = OwnerActor->GetActorRotation();

	if (UCameraComponent* CameraComp = OwnerActor->FindComponentByClass<UCameraComponent>())
	{
		ThrowDir = CameraComp->GetForwardVector();
		SpawnLocation = CameraComp->GetComponentLocation() + (ThrowDir * 120.0f);
		SpawnRotation = CameraComp->GetComponentRotation();
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = OwnerActor;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	
	ASeedShrapnelProjectile* SpawnedSeed = GetWorld()->SpawnActor<ASeedShrapnelProjectile>(
		SeedShrapnelClass,
		SpawnLocation,
		SpawnRotation,
		SpawnParams
	);

	if (SpawnedSeed)
	{
		SpawnedSeed->InitMainSeed(
			OwnerActor,
			ThrowDir,
			SeedFlightSpeed,
			SeedInitialDamage,
			SeedBaseExplosionDamage,
			SeedDamageAccumulationPercent,
			SeedDuration,
			SeedExplosionRadius,
			SeedSecondaryDamage,
			SeedMaxSecondaryTargets,
			SeedShrapnelSpeed,
			SeedShrapnelClass,
			SeedAttachEffect,
			SeedExplosionEffect
		);
	}
}


void USkillManager::ResetSeedCooldown()
{
	bCanUseSeed = true;
}

float USkillManager::GetSeedRemainingCooldown() const
{
	if (bCanUseSeed || !GetWorld()) return 0.0f;
	return GetWorld()->GetTimerManager().GetTimerRemaining(SeedTimerHandle);
}

void USkillManager::UpgradeSeedShrapnelCount(int32 BonusCount)
{
	SeedMaxSecondaryTargets = FMath::Max(1, SeedMaxSecondaryTargets + BonusCount);
}


void USkillManager::PerformBasicAttack()
{
	if (!bCanBasicAttack) return;

	AActor* OwnerActor = GetOwner();
	if (!OwnerActor) return;

	bCanBasicAttack = false;
	GetWorld()->GetTimerManager().SetTimer(BasicAttackTimerHandle, this, &USkillManager::ResetBasicAttackCooldown, BasicAttackCooldown, false);
	OnBasicAttackPerformed.Broadcast(BasicAttackCooldown);

	FVector TraceStart = OwnerActor->GetActorLocation();
	FVector AttackDir = OwnerActor->GetActorForwardVector();

	if (UCameraComponent* CameraComp = OwnerActor->FindComponentByClass<UCameraComponent>())
	{
		TraceStart = CameraComp->GetComponentLocation();
		AttackDir = CameraComp->GetForwardVector();
	}

	FVector TraceEnd = TraceStart + (AttackDir * BasicAttackRange);
	FHitResult HitResult;
	FCollisionQueryParams QueryParams;
	QueryParams.AddIgnoredActor(OwnerActor);

	
	bool bHit = GetWorld()->SweepSingleByChannel(
		HitResult,
		TraceStart,
		TraceEnd,
		FQuat::Identity,
		ECC_Pawn,
		FCollisionShape::MakeSphere(BasicAttackRadius),
		QueryParams
	);

	if (bHit)
	{
		if (AEnemyCharacter* HitEnemy = Cast<AEnemyCharacter>(HitResult.GetActor()))
		{
			AController* InstigatorCtrl = OwnerActor->GetInstigatorController();
			UGameplayStatics::ApplyDamage(HitEnemy, BasicAttackDamage, InstigatorCtrl, OwnerActor, UDamageType::StaticClass());
		}
	}
}

void USkillManager::ResetBasicAttackCooldown()
{
	bCanBasicAttack = true;
}