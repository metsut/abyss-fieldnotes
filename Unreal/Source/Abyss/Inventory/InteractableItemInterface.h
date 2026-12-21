#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "ItemStack.h"
#include "InteractableItemInterface.generated.h"

UINTERFACE(BlueprintType)
class ABYSS_API UInteractableItemInterface : public UInterface
{
	GENERATED_BODY()
};

class ABYSS_API IInteractableItemInterface
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category="Inventory")
	bool CanBePickedUp() const;

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category="Inventory")
	FItemStack GetItemStack() const;

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category="Inventory")
	void OnPickedUp();
};
