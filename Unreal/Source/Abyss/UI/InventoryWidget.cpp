#include "InventoryWidget.h"
#include "InventorySlotWidget.h"
#include "../Inventory/InventoryComponent.h"
#include "Components/UniformGridPanel.h"
#include "Components/UniformGridSlot.h"

void UInventoryWidget::NativeConstruct()
{
	Super::NativeConstruct();
}

void UInventoryWidget::InitializeInventory(UInventoryComponent* InInventory)
{
	LinkedInventory = InInventory;

	if (LinkedInventory)
	{
		LinkedInventory->OnInventoryChanged.AddDynamic(this, &UInventoryWidget::RefreshInventory);
	}

	RefreshInventory();
}

void UInventoryWidget::RefreshInventory()
{
	if (!SlotsGrid || !LinkedInventory || !SlotWidgetClass)
	{
		return;
	}

	SlotsGrid->ClearChildren();
	CreatedSlots.Empty();

	const TArray<FItemStack>& Items = LinkedInventory->GetItems();

	for (int32 i = 0; i < Items.Num(); ++i)
	{
		UInventorySlotWidget* SlotWidget = CreateWidget<UInventorySlotWidget>(GetWorld(), SlotWidgetClass);
		if (!SlotWidget) continue;

		SlotWidget->SetSlotData(Items[i]);
		CreatedSlots.Add(SlotWidget);

		const int32 Row = i / Columns;
		const int32 Col = i % Columns;

		SlotsGrid->AddChildToUniformGrid(SlotWidget, Row, Col);
	}
}
