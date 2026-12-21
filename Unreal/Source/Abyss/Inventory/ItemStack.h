#pragma once

#include "CoreMinimal.h"
#include "ItemStack.generated.h"

class UItemDefinition;

USTRUCT(BlueprintType)
struct FItemStack
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Item")
	TObjectPtr<UItemDefinition> ItemDefinition = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Item")
	int32 Quantity = 0;

	FItemStack() {}

	FItemStack(UItemDefinition* InDefinition, int32 InQuantity)
		: ItemDefinition(InDefinition), Quantity(InQuantity)
	{
	}

	bool IsValid() const
	{
		return ItemDefinition != nullptr && Quantity > 0;
	}
};
