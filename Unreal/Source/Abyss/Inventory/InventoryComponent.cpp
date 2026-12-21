#include "InventoryComponent.h"
#include "ItemDefinition.h"

UInventoryComponent::UInventoryComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UInventoryComponent::BeginPlay()
{
	Super::BeginPlay();
	Items.SetNum(MaxSlots);
}

void UInventoryComponent::BroadcastChanged()
{
	OnInventoryChanged.Broadcast();
}

bool UInventoryComponent::AddItem(const FItemStack& ItemStack)
{
	if (!ItemStack.IsValid())
	{
		return false;
	}

	int32 Remaining = ItemStack.Quantity;

	for (FItemStack& Slot : Items)
	{
		if (Remaining <= 0) break;

		if (Slot.IsValid() && Slot.ItemDefinition == ItemStack.ItemDefinition)
		{
			const int32 MaxStack = FMath::Max(1, Slot.ItemDefinition->MaxStackSize);
			const int32 Space = MaxStack - Slot.Quantity;
			const int32 ToAdd = FMath::Min(Space, Remaining);

			if (ToAdd > 0)
			{
				Slot.Quantity += ToAdd;
				Remaining -= ToAdd;
			}
		}
	}


	for (FItemStack& Slot : Items)
	{
		if (Remaining <= 0) break;

		if (!Slot.IsValid())
		{
			const int32 ToAdd = FMath::Min(FMath::Max(1, ItemStack.ItemDefinition->MaxStackSize), Remaining);
			Slot = FItemStack(ItemStack.ItemDefinition, ToAdd);
			Remaining -= ToAdd;
		}
	}

	const bool bAdded = Remaining <= 0;
	if (bAdded)
	{
		UE_LOG(LogTemp, Warning, TEXT("Item added to inventory: %s x%d"),
			*GetNameSafe(ItemStack.ItemDefinition), ItemStack.Quantity);

		BroadcastChanged();
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("Failed to add item to inventory: %s x%d"),
			*GetNameSafe(ItemStack.ItemDefinition), ItemStack.Quantity);
	}

	return bAdded;
}

bool UInventoryComponent::RemoveItemByIndex(int32 Index, int32 Amount)
{
	if (!Items.IsValidIndex(Index) || Amount <= 0 || !Items[Index].IsValid())
	{
		return false;
	}

	Items[Index].Quantity -= Amount;
	if (Items[Index].Quantity <= 0)
	{
		Items[Index] = FItemStack();
	}

	BroadcastChanged();
	return true;
}

FItemStack UInventoryComponent::GetItemAt(int32 Index) const
{
	return Items.IsValidIndex(Index) ? Items[Index] : FItemStack();
}
