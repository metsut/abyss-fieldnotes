#include "ABoomerangP.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/RotatingMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "EnemyCharacter.h"
AABoomerangP::AABoomerangP()
{
 	
	PrimaryActorTick.bCanEverTick = true;

	CollisionSphere = CreateDefaultSubobject<USphereComponent>(TEXT("CollisionSphere"));
	RootComponent = CollisionSphere;
	CollisionSphere->InitSphereRadius(60.0f);
	CollisionSphere->SetCollisionProfileName(TEXT("OverlapAllDynamic"));

	BoomerangMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BoomerangMesh"));
	BoomerangMesh -> SetupAttachment(RootComponent);
	BoomerangMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	RotatingMovement = CreateDefaultSubobject<URotatingMovementComponent>(TEXT("RotatintMovement"));
	RotatingMovement->RotationRate = FRotator(0.0f, SpinSpeed, 0.0f);
}


void AABoomerangP::BeginPlay()
{
	Super::BeginPlay();

	if (RotatingMovement)
	{
		RotatingMovement->RotationRate = FRotator(0.0f, SpinSpeed, 0.0f);
	}

	CollisionSphere->OnComponentBeginOverlap.AddDynamic(this, &AABoomerangP::OnSphereBeginOverlap);

}

void AABoomerangP::InitBoomerang(AActor* InOwnerActor, FVector ThrowDirection, float InDamage, float InMaxDistance, float InSpeed)
{
	ThrowerActor = InOwnerActor;
	CurrentDirection = ThrowDirection.GetSafeNormal();
	Damage = InDamage;
	MaxDistance = InMaxDistance;
	FlightSpeed = FMath::Max(InSpeed, 100.0f);
	StartLocation = GetActorLocation();

	StrLocation = StartLocation;
	RightDirection = FVector::CrossProduct(FVector::UpVector, CurrentDirection).GetSafeNormal();

	
	OutboundDuration = MaxDistance / FlightSpeed;
	FlightTimer = 0.0f;
	bIsReturning = false;
}


void AABoomerangP::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!ThrowerActor)
	{
		Destroy();
		return;
	}

	if (!bIsReturning)
	{
		
		FlightTimer += DeltaTime;
		float Progress = FMath::Clamp(FlightTimer / OutboundDuration, 0.0f, 1.0f);

		StrLocation += CurrentDirection * FlightSpeed * DeltaTime;
		float CurveOffset = FMath::Sin(Progress * PI) * ArcWidth;

		SetActorLocation(StrLocation + (RightDirection * CurveOffset));

		if (Progress >= 1.0f)
		{
			bIsReturning = true;
			ReturnStartDistance = FMath::Max(FVector::Dist(StrLocation, ThrowerActor->GetActorLocation()), 1.0f);
		}
	}
	else
	{
	
		FVector TargetLocation = ThrowerActor->GetActorLocation() + FVector(0.0f, 0.0f, 40.0f);
		FVector ToPlayer = TargetLocation - StrLocation;
		float DistanceToPlayer = ToPlayer.Size();

		
		float ReturnSpeed = FlightSpeed * 1.3f;
		FVector ReturnDir = ToPlayer.GetSafeNormal();
		StrLocation += ReturnDir * ReturnSpeed * DeltaTime;

		
		float ReturnProgress = 1.0f - FMath::Clamp(DistanceToPlayer / ReturnStartDistance, 0.0f, 1.0f);
		float CurveOffset = FMath::Sin(ReturnProgress * PI) * (-ArcWidth);

		SetActorLocation(StrLocation + (RightDirection * CurveOffset));

		
		if (DistanceToPlayer <= FMath::Max(40.0f, ReturnSpeed * DeltaTime))
		{
			Destroy();
		}
	}
}
void AABoomerangP::OnSphereBeginOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (!OtherActor || OtherActor == this) return;

	
	if (bIsReturning && OtherActor == ThrowerActor)
	{
		Destroy();
		return;
	}

	
	if (OtherActor == ThrowerActor) return;

	TSet<AActor*>& CurrentHitList = bIsReturning ? HitActorsInbound : HitActorsOutbound;
	if (CurrentHitList.Contains(OtherActor)) return;

	if (AEnemyCharacter* Enemy = Cast<AEnemyCharacter>(OtherActor))
	{
		CurrentHitList.Add(OtherActor);

		AController* InstigatorController = ThrowerActor ? ThrowerActor->GetInstigatorController() : nullptr;
		UGameplayStatics::ApplyDamage(Enemy, Damage, InstigatorController, ThrowerActor, UDamageType::StaticClass());
	}
}


