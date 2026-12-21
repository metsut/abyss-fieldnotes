// Fill out your copyright notice in the Description page of Project Settings.
#include "EnemySpawner.h"
#include "Components/BoxComponent.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "Kismet/GameplayStatics.h"
#include "EnemyCharacter.h"

AEnemySpawner::AEnemySpawner()
{
	PrimaryActorTick.bCanEverTick = false;
	SpawnEnemy = CreateDefaultSubobject<UBoxComponent>(TEXT("SpawnEnemy"));
	RootComponent = SpawnEnemy;
	SpawnEnemy->SetBoxExtent(SizeVolume / 2);
}

void AEnemySpawner::BeginPlay()
{
	Super::BeginPlay();
	GetWorldTimerManager().SetTimer(TimerHandle, this, &AEnemySpawner::SpawnWave, EnemyTimer, true);
}

void AEnemySpawner::SpawnWave()
{
	if (!EnemyClass || !SpawnEnemy || QuantityEnemy <= 0) {
		UE_LOG(LogTemp, Error, TEXT("Absent EnemyClass or SpawnEneme element"));
		return;
	}
	int32 EliteIndex = FMath::RandRange(0, QuantityEnemy - 1);

	for (int32 i = 0; i < QuantityEnemy; i++)
	{
		FVector BoxLoc = SpawnEnemy->GetComponentLocation();
		FVector BoxExtent = SpawnEnemy->GetUnscaledBoxExtent();

		FVector RandomPoint = BoxLoc + FVector
		(
			FMath::FRandRange(-BoxExtent.X, BoxExtent.X),
			FMath::FRandRange(-BoxExtent.Y, BoxExtent.Y),
			FMath::FRandRange(-BoxExtent.Z, BoxExtent.Z)
		);
		FVector Start = RandomPoint + FVector(0.f, 0.f, 100.f);
		FVector End = RandomPoint - FVector(0.f, 0.f, 1000.f);
		FHitResult Hit;

		if (GetWorld()->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility))
		{
			RandomPoint = Hit.ImpactPoint + FVector(0.f, 0.f, 100.f);
		}
		FActorSpawnParameters SpawnParams;
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
		AEnemyCharacter* MyEnemy = GetWorld()->SpawnActor<AEnemyCharacter>
			(
				EnemyClass,
				RandomPoint,
				FRotator::ZeroRotator,
				SpawnParams
			);

		if (MyEnemy)
		{
			MyEnemy->ApplyWaveBuff(CurrentStrength);

			if (i == EliteIndex)
			{
				MyEnemy->MakeElite();
			}
		}
	}
	CurrentStrength *= GainStrongEnemy;
}
