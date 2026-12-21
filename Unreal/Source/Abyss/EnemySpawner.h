// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EnemySpawner.generated.h"
class UBoxComponent;
class AEnemyCharacter;

UCLASS()
class ABYSS_API AEnemySpawner : public AActor
{
	GENERATED_BODY()
	
public:	
	AEnemySpawner();


protected:
	virtual void BeginPlay() override;

	void SpawnWave();
	//enemy
	UPROPERTY(EditAnywhere, Category="Spawning")
	TSubclassOf<AEnemyCharacter> EnemyClass;

	//spawn points
	UPROPERTY(VisibleAnywhere, Category="Spawning")
	UBoxComponent* SpawnEnemy;

	//size volume
	UPROPERTY(EditAnywhere, Category = "Spawning")
	FVector SizeVolume = FVector(1000.f, 1000.f, 100.f);

	//quantity enemy
	UPROPERTY(EditAnywhere, Category="Spawning")
	int32 QuantityEnemy = 5;

	//secondory timer
	UPROPERTY(EditAnywhere, Category = "Spawning")
	float EnemyTimer = 5.0f;
	//Gaint
	UPROPERTY(EditAnywhere, Category = "Spawning")
	float GainStrongEnemy = 1.2f;
private:
	FTimerHandle TimerHandle;

	float CurrentStrength = 1.0f;
	
	



};
