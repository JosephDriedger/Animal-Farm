#include "Interactable/ItemPickup.h"

#include "Components/InventoryComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Data/ItemDataAsset.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"

AItemPickup::AItemPickup()
{
	PrimaryActorTick.bCanEverTick = false;
	Collision = CreateDefaultSubobject<USphereComponent>(TEXT("Collision"));
	SetRootComponent(Collision);
	Collision->InitSphereRadius(24.0f);
	Collision->SetCollisionProfileName(TEXT("BlockAllDynamic"));
	Collision->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
	Collision->SetSimulatePhysics(true);
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(Collision);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mesh->SetRelativeScale3D(FVector(0.35f));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> DefaultMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (DefaultMesh.Succeeded()) Mesh->SetStaticMesh(DefaultMesh.Object);
}

void AItemPickup::Interact(AActor* Interactor, UPrimitiveComponent* HitComponent)
{
	if (!IsValid(Interactor) || !IsValid(Item) || Quantity <= 0 || IsActorBeingDestroyed()) return;
	if (UInventoryComponent* Inventory = Interactor->FindComponentByClass<UInventoryComponent>())
	{
		Quantity -= Inventory->AddItems(Item, Quantity);
		if (Quantity == 0) Destroy();
	}
}
