#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ABoomerangP.generated.h"

class USphereComponent;
class UStaticMeshComponent;
class URotatingMovementComponent;
UCLASS()
class ABYSS_API AABoomerangP : public AActor
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	AABoomerangP();
	
	void InitBoomerang(AActor* InOwnerActor, FVector ThrowDirection, float InDamage, float InMaxDistance, float InSpeed);

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Components")
	USphereComponent* CollisionSphere;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Components")
	UStaticMeshComponent* BoomerangMesh;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Components")
	URotatingMovementComponent* RotatingMovement;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boomerang|Flight")
	float ArcWidth = 250.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Boomerang|Visuals")
	float SpinSpeed = 1000.0f;

	float Damage = 40.0f;
	float MaxDistance = 1200.0f;
	float FlightSpeed = 1600.0f;

private:	
	UPROPERTY()
	AActor* ThrowerActor;

	float FlightTimer = 0.0f;
	float OutboundDuration = 0.75f;

	FVector StartLocation;
	FVector CurrentDirection;
	bool bIsReturning = false;
	TSet<AActor*> HitActorsOutbound;
	TSet<AActor*> HitActorsInbound;

	FVector StrLocation; //опорная точка по прямой
	FVector RightDirection; //вектор в право относительно броска
	float ReturnStartDistance = 1200.0f; // дистанция до игрока в момент разворота


	UFUNCTION()
	void OnSphereBeginOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);


	
};
