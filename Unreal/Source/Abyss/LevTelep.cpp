// Fill out your copyright notice in the Description page of Project Settings.
#include "LevTelep.h"
#include "Components/StaticMeshComponent.h"
#include "Blueprint/UserWidget.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/Character.h"
#include "Camera/PlayerCameraManager.h"

ALevTelep::ALevTelep()
{
	PrimaryActorTick.bCanEverTick = true;

	MeshC = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MeshComp"));
	RootComponent = MeshC;
}

void ALevTelep::BeginPlay()
{
	Super::BeginPlay();
	PlayerChar = UGameplayStatics::GetPlayerCharacter(GetWorld(), 0);
}

void ALevTelep::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!PlayerChar) return;

	
	APlayerCameraManager* CamManager = UGameplayStatics::GetPlayerCameraManager(GetWorld(), 0);
	if (!CamManager) return;

	FVector Start = CamManager->GetCameraLocation();
	FVector Forward = CamManager->GetActorForwardVector();
	FVector End = Start + (Forward * 1500.0f);

	FHitResult Hit;
	FCollisionQueryParams Params;
	Params.AddIgnoredActor(PlayerChar);

	bool bHit = GetWorld()->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Params);

	if (bHit && Hit.GetActor() == this)
	{
		SetPromt(true);
	}
	else
	{
		SetPromt(false);
	}
}

void ALevTelep::SetPromt(bool bVisible)
{
	if (bVisible == VisiblePromt) return;
	VisiblePromt = bVisible;

	if (VisiblePromt && !PromtWidget && PromtWidgetClass)
	{
		PromtWidget = CreateWidget<UUserWidget>(GetWorld(), PromtWidgetClass);
		if (PromtWidget) PromtWidget->AddToViewport();
	}
	else if (!VisiblePromt && PromtWidget)
	{
		PromtWidget->RemoveFromParent();
		PromtWidget = nullptr;
	}
}
