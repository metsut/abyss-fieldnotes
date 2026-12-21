#include "InventoryInteractionComponent.h"
#include "InventoryComponent.h"
#include "InteractableItemInterface.h"
#include "GameFramework/Actor.h"
#include "Engine/World.h"
#include "DrawDebugHelpers.h"

UInventoryInteractionComponent::UInventoryInteractionComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UInventoryInteractionComponent::BeginPlay()
{
	Super::BeginPlay();
	InventoryComponent = GetOwner()->FindComponentByClass<UInventoryComponent>();
}

bool UInventoryInteractionComponent::TryPickup()
{
	if (!GetOwner() || !InventoryComponent)
	{
		return false;
	}

	UWorld* World = GetWorld();
	if (!World) return false;

	FVector ViewLocation;
	FRotator ViewRotation;
	GetOwner()->GetActorEyesViewPoint(ViewLocation, ViewRotation);

	const FVector Start = ViewLocation;
	const FVector End = Start + ViewRotation.Vector() * TraceDistance;

	FHitResult Hit;
	FCollisionQueryParams Params;
	Params.AddIgnoredActor(GetOwner());

	const bool bHit = World->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Params);

#if ENABLE_DRAW_DEBUG
	DrawDebugLine(World, Start, End, bHit ? FColor::Green : FColor::Red, false, 1.0f, 0, 1.5f);
#endif

	if (!bHit || !Hit.GetActor())
	{
		return false;
	}

	AActor* HitActor = Hit.GetActor();

	if (HitActor->GetClass()->ImplementsInterface(UInteractableItemInterface::StaticClass()))
	{
		if (IInteractableItemInterface::Execute_CanBePickedUp(HitActor))
		{
			const FItemStack Stack = IInteractableItemInterface::Execute_GetItemStack(HitActor);
			if (InventoryComponent->AddItem(Stack))
			{
				IInteractableItemInterface::Execute_OnPickedUp(HitActor);
				return true;
			}
		}
	}

	return false;
}
