#include "ConeSkillComponent.h"
#include "EnemyCharacter.h"
#include "Camera/CameraComponent.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraFunctionLibrary.h"
#include "Engine/OverlapResult.h"

UConeSkillComponent::UConeSkillComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UConeSkillComponent::ActivateConeSkill()
{
	if (!bCanUseSkill) return;

	AActor* OwnerActor = GetOwner();
	if (!OwnerActor) return;

	bCanUseSkill = false;
	GetWorld()->GetTimerManager().SetTimer(CooldownTimerHandle, this, &UConeSkillComponent::ResetCooldown, CooldownDuration, false);
	OnSkillActivated.Broadcast(CooldownDuration);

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
		FCollisionShape::MakeSphere(SkillRange),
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

		float DotProduct = FVector::DotProduct(ForwardDirection, DirectionToTarget);
		if (DotProduct >= CosThreshold)
		{
			float ProximityAlpha = 1.0f - FMath::Clamp(Distance / SkillRange, 0.0f, 1.0f);
			float CurrentKnockbackForce = FMath::Lerp(MinKnockbackForce, MaxKnockbackForce, ProximityAlpha);

			if (AEnemyCharacter* Enemy = Cast<AEnemyCharacter>(HitActor))
			{
				FVector HorizontalDir = FVector(DirectionToTarget.X, DirectionToTarget.Y, 0.0f).GetSafeNormal();
				FVector LaunchVelocity = (HorizontalDir * CurrentKnockbackForce) + FVector(0.0f, 0.0f, UpwardKnockbackBoost);

				Enemy->ApplyKnockback(LaunchVelocity, EnemyStunDuration);
			}

			UGameplayStatics::ApplyDamage(HitActor, BaseDamage, InstigatorController, OwnerActor, UDamageType::StaticClass());
		}
	}
}

void UConeSkillComponent::ResetCooldown()
{
	bCanUseSkill = true;
}

float UConeSkillComponent::GetRemainingCooldown() const
{
	if (bCanUseSkill || !GetWorld()) return 0.0f;
	return GetWorld()->GetTimerManager().GetTimerRemaining(CooldownTimerHandle);
}
