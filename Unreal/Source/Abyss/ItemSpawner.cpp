#include "ItemSpawner.h"
#include "SpawnVolume.h"
#include "Kismet/GameplayStatics.h"

AItemSpawner::AItemSpawner()
{
	PrimaryActorTick.bCanEverTick = false;
}

void AItemSpawner::BeginPlay()
{
	Super::BeginPlay();
	SpawnItemsInAllVolume();
}

void AItemSpawner::SpawnItemsInAllVolume()
{
	if (!ItemClass)
	{
		UE_LOG(LogTemp, Error, TEXT("Не выбран класс спавн отменен"));
		return;
	}

	TArray<AActor*> FoundVolumes;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), ASpawnVolume::StaticClass(), FoundVolumes);

	for (AActor* VolumeActor : FoundVolumes)
	{
		ASpawnVolume* Volume = Cast<ASpawnVolume>(VolumeActor);
		if (!Volume) continue;

		for (int32 i = 0; i < ItemQuantity; i++)
		{
			FVector SpawnLoc = Volume->RandomInVolume();
			FVector RandomPoint = SpawnLoc;

			FVector Start = SpawnLoc;
			FVector End = SpawnLoc - FVector(0.f, 0.f, 5000.f);

			FHitResult HitResult;
			FCollisionQueryParams QueryParams;
			QueryParams.AddIgnoredActor(this);

			bool bHit = GetWorld()->LineTraceSingleByChannel(
				HitResult,
				Start,
				End,
				ECC_Visibility,
				QueryParams

			);
			if (bHit)
			{
				SpawnLoc = HitResult.ImpactPoint + FVector(0.f, 0.f, 50.f);
			}


			FActorSpawnParameters SpawnParams;
			SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			GetWorld()->SpawnActor<AActor>(
				ItemClass,
				SpawnLoc,
				FRotator::ZeroRotator,
				SpawnParams
			);
		}
	}
}