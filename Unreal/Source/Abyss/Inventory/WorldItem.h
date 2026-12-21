#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "InteractableItemInterface.h"
#include "WorldItem.generated.h"

class USphereComponent;
class UStaticMeshComponent;
class UItemDefinition;

UCLASS()
class ABYSS_API AWorldItem : public AActor, public IInteractableItemInterface
{
	GENERATED_BODY()

public:
	AWorldItem();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Item")
	TObjectPtr<USphereComponent> CollisionSphere;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Item")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Item")
	TObjectPtr<UItemDefinition> ItemDefinition;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Item")
	int32 Quantity = 1;

	virtual bool CanBePickedUp_Implementation() const override;
	virtual FItemStack GetItemStack_Implementation() const override;
	virtual void OnPickedUp_Implementation() override;
};
