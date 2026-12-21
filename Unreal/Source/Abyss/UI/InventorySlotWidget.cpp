#include "InventorySlotWidget.h"
#include "../Inventory/ItemDefinition.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Engine/Texture2D.h"

void UInventorySlotWidget::NativeConstruct()
{
	Super::NativeConstruct();
	SetSlotData(SlotData);

}

void UInventorySlotWidget::SetSlotData(const FItemStack& InStack)
{
	SlotData = InStack;

	UE_LOG(LogTemp, Warning, TEXT("SetSlotData called! IsValid: %d, ItemDef: %s, Icon: %s, ItemIconWidget: %s"),
		SlotData.IsValid() ? 1 : 0,
		*GetNameSafe(SlotData.ItemDefinition),
		SlotData.ItemDefinition ? *GetNameSafe(SlotData.ItemDefinition->Icon) : TEXT("NoDef"),
		*GetNameSafe(ItemIcon));

	if (!SlotData.IsValid())
	{
		if (QuantityText)
		{
			QuantityText->SetText(FText::GetEmpty());
		}
		if (ItemIcon)
		{
			ItemIcon->SetVisibility(ESlateVisibility::Hidden);

		}
		return;
	}

	if (QuantityText)
	{
		if (SlotData.Quantity > 1)
		{
			QuantityText->SetText(FText::AsNumber(SlotData.Quantity));
		}
		else
		{
			QuantityText->SetText(FText::GetEmpty());
		}
	}

	if (ItemIcon && SlotData.ItemDefinition && SlotData.ItemDefinition->Icon)
	{
		ItemIcon->SetVisibility(ESlateVisibility::Visible);
		ItemIcon->SetBrushFromTexture(SlotData.ItemDefinition->Icon);
	}
}
