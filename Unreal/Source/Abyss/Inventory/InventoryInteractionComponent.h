#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "InventoryInteractionComponent.generated.h"

class UInventoryComponent;

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class ABYSS_API UInventoryInteractionComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UInventoryInteractionComponent();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Interaction")
	float TraceDistance = 300.f;

	UFUNCTION(BlueprintCallable, Category="Interaction")
	bool TryPickup();

protected:
	virtual void BeginPlay() override;

private:
	UPROPERTY()
	TObjectPtr<UInventoryComponent> InventoryComponent;
};
