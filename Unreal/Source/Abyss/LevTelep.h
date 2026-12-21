// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "LevTelep.generated.h"


class UStaticMeshComponent;
class UUserWidget;
class ACharacter;


UCLASS()
class ABYSS_API ALevTelep : public AActor
{
	GENERATED_BODY()
	
public:	
	virtual void Tick(float DeltaTime) override;
	// Sets default values for this actor's properties
	ALevTelep();
	void SetPromt(bool bVisible);
protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;


	UPROPERTY(EditAnywhere, Category = "UI" )
	TSubclassOf<class UUserWidget> PromtWidgetClass;

	UPROPERTY()
	class UUserWidget* PromtWidget;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UStaticMeshComponent* MeshC;

	UPROPERTY(EditAnywhere, Category = "Teleport")
	FName LevelToLoad;

	UPROPERTY()
	ACharacter* PlayerChar;
	UPROPERTY(BlueprintReadOnly, Category = "UI")
	bool VisiblePromt = false;

	//UFUNCTION()
	//void OnBeginOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	//UFUNCTION()
	//void OnEndOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);

};
