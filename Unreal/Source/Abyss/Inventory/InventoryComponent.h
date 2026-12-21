#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ItemStack.h"
#include "InventoryComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnInventoryChanged);

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class ABYSS_API UInventoryComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UInventoryComponent();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Inventory")
	int32 MaxSlots = 60;

	UPROPERTY(BlueprintAssignable, Category="Inventory")
	FOnInventoryChanged OnInventoryChanged;

	UFUNCTION(BlueprintCallable, Category="Inventory")
	bool AddItem(const FItemStack& ItemStack);

	UFUNCTION(BlueprintCallable, Category="Inventory")
	bool RemoveItemByIndex(int32 Index, int32 Amount);

	UFUNCTION(BlueprintCallable, Category="Inventory")
	const TArray<FItemStack>& GetItems() const { return Items; }

	UFUNCTION(BlueprintCallable, Category="Inventory")
	FItemStack GetItemAt(int32 Index) const;

protected:
	virtual void BeginPlay() override;

private:
	UPROPERTY()
	TArray<FItemStack> Items;

	void BroadcastChanged();
};
