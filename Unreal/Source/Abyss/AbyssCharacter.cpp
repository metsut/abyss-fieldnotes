#include "AbyssCharacter.h"
#include "Inventory/InventoryComponent.h"
#include "Inventory/InventoryInteractionComponent.h"
#include "Components/InputComponent.h"

AAbyssCharacter::AAbyssCharacter()
{
	PrimaryActorTick.bCanEverTick = true;

	InventoryComponent = CreateDefaultSubobject<UInventoryComponent>(TEXT("InventoryComponent"));
	InventoryInteractionComponent = CreateDefaultSubobject<UInventoryInteractionComponent>(TEXT("InventoryInteractionComponent"));
}

void AAbyssCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	PlayerInputComponent->BindAction("Pickup", IE_Pressed, this, &AAbyssCharacter::Pickup);
}

void AAbyssCharacter::Pickup()
{
	if (InventoryInteractionComponent)
	{
		InventoryInteractionComponent->TryPickup();
	}
}
