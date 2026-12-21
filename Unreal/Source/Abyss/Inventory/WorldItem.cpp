#include "WorldItem.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"

AWorldItem::AWorldItem()
{
	PrimaryActorTick.bCanEverTick = false;

	CollisionSphere = CreateDefaultSubobject<USphereComponent>(TEXT("CollisionSphere"));
	SetRootComponent(CollisionSphere);
	CollisionSphere->SetSphereRadius(60.f);
	CollisionSphere->SetCollisionProfileName(TEXT("OverlapAllDynamic"));

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(CollisionSphere);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

bool AWorldItem::CanBePickedUp_Implementation() const
{
	return ItemDefinition != nullptr && Quantity > 0;
}

FItemStack AWorldItem::GetItemStack_Implementation() const
{
	return FItemStack(ItemDefinition, Quantity);
}

void AWorldItem::OnPickedUp_Implementation()
{
	Destroy();
}
