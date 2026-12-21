#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "SeedOfCorruptionComponent.generated.h"

class UNiagaraSystem;
class ASeedShrapnelProjectile;

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class ABYSS_API USeedOfCorruptionComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	USeedOfCorruptionComponent();

	void InitializeSeed(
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
		UNiagaraSystem* InExplosionVFX
	);

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UPROPERTY()
	AActor* InstigatorActor;

	UPROPERTY()
	class UNiagaraComponent* ActiveAttachVFXComponent;

	UPROPERTY()
	UNiagaraSystem* ExplosionVFX;

	UPROPERTY()
	TSubclassOf<ASeedShrapnelProjectile> ShrapnelClass;

	float BaseExplosionDamage = 100.0f;
	float AccumulatedDamagePercent = 0.5f;
	float ExplosionRadius = 600.0f;
	float SecondaryDamage = 45.0f;
	int32 MaxSecondaryTargets = 3;
	float ShrapnelSpeed = 1800.0f;

	float AccumulatedDamage = 0.0f;
	bool bHasExploded = false;
	FTimerHandle DetonationTimerHandle;

	UFUNCTION()
	void OnOwnerTakeAnyDamage(AActor* DamagedActor, float Damage, const class UDamageType* DamageType, class AController* InstigatedBy, AActor* DamageCauser);

	void Detonate();
};
