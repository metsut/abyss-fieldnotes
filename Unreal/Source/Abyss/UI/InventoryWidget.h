#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "InventoryWidget.generated.h"

class UInventoryComponent;
class UUniformGridPanel;
class UInventorySlotWidget;

UCLASS()
class ABYSS_API UInventoryWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Inventory")
	void InitializeInventory(UInventoryComponent* InInventory);

protected:
	virtual void NativeConstruct() override;

	UFUNCTION()
	void RefreshInventory();

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UUniformGridPanel> SlotsGrid;

	UPROPERTY(EditDefaultsOnly, Category = "Inventory")
	TSubclassOf<UInventorySlotWidget> SlotWidgetClass;

	UPROPERTY(EditDefaultsOnly, Category = "Inventory")
	int32 Columns = 5;

private:
	UPROPERTY()
	TObjectPtr<UInventoryComponent> LinkedInventory;

	UPROPERTY()
	TArray<TObjectPtr<UInventorySlotWidget>> CreatedSlots;
};
