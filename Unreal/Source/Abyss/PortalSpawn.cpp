// Fill out your copyright notice in the Description page of Project Settings.


#include "PortalSpawn.h"
#include "Engine/World.h"

// Sets default values
APortalSpawn::APortalSpawn()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = false;

}

// Called when the game starts or when spawned
void APortalSpawn::BeginPlay()
{
	Super::BeginPlay();
	if (!PortalClass || PortalLoc.Num() == 0) return;

	int32 RandomIndex = FMath::RandRange(0, PortalLoc.Num() - 1);
	FVector SpawnLocation = PortalLoc[RandomIndex];

	FVector Start = SpawnLocation + FVector(0.f, 0.f, 100.f);
	FVector End = SpawnLocation - FVector(0.f, 0.f, 1000.f);
	FHitResult Hit;
	if (GetWorld()->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility))
	{
		SpawnLocation = Hit.ImpactPoint + FVector(0.f, 0.f, 50.f);
	}
	
	FActorSpawnParameters SpawnParams;

	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	
	GetWorld()->SpawnActor<AActor>(PortalClass, SpawnLocation, FRotator::ZeroRotator, SpawnParams);
}


