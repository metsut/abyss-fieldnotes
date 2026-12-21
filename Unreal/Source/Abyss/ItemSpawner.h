#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ItemSpawner.generated.h"

class ASpawnVolume;

UCLASS()
class ABYSS_API AItemSpawner : public AActor
{
	GENERATED_BODY()

public:
	AItemSpawner();

	virtual void BeginPlay() override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawning")
	TSubclassOf<AActor> ItemClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawning")
	int32 ItemQuantity = 5;

protected:
	void SpawnItemsInAllVolume();
};