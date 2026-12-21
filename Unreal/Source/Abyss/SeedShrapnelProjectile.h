#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SeedShrapnelProjectile.generated.h"

class USphereComponent;
class UStaticMeshComponent;
class UNiagaraSystem;

UCLASS()
class ABYSS_API ASeedShrapnelProjectile : public AActor
{
	GENERATED_BODY()

public:
	ASeedShrapnelProjectile();

	// Режим 1: Инициализация осколка (самонаведение в соседнего врага)
	void InitShrapnel(AActor* InInstigatorActor, AActor* InTargetActor, float InDamage, float InSpeed);

	// Режим 2: Инициализация главного семени при броске игроком по прицелу
	void InitMainSeed(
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
		UNiagaraSystem* InExplosionVFX
	);

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	USphereComponent* CollisionSphere;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UStaticMeshComponent* ShrapnelMesh;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shrapnel|Visuals")
	FRotator SpinRate = FRotator(360.0f, 720.0f, 0.0f);

private:
	UPROPERTY()
	AActor* InstigatorActor;

	UPROPERTY()
	AActor* TargetActor;

	UPROPERTY()
	TSubclassOf<ASeedShrapnelProjectile> ShrapnelClass;

	UPROPERTY()
	UNiagaraSystem* AttachVFX;

	UPROPERTY()
	UNiagaraSystem* ExplosionVFX;

	
	float FlightSpeed = 300.0f;
	bool bIsMainSeed = false;
	bool bIsAttached = false;
	bool bHasHit = false;

	
	float Damage = 45.0f;

	FVector FreeFlightDirection;
	float InitialDamage = 20.0f;
	float BaseExplosionDamage = 100.0f;
	float AccumulatedDamagePercent = 0.5f;
	float Duration = 5.0f;
	float ExplosionRadius = 800.0f;
	float SecondaryDamage = 45.0f;
	int32 MaxSecondaryTargets = 3;
	float ShrapnelSpeed = 900.0f;

	void HitShrapnelTarget();

	UFUNCTION()
	void OnMainSeedOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);
};
