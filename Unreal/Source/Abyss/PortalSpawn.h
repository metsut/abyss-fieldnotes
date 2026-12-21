// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PortalSpawn.generated.h"

UCLASS()
class ABYSS_API APortalSpawn : public AActor
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	APortalSpawn();

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;
	UPROPERTY(EditAnywhere, Category = "Portal")
	TSubclassOf<AActor> PortalClass;

	UPROPERTY(EditAnywhere, Category = "Portal")
	TArray<FVector> PortalLoc;



};
