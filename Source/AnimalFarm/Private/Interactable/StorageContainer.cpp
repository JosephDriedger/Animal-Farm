#include "Interactable/StorageContainer.h"

#include "Character/PlayerCharacter.h"
#include "Components/StaticMeshComponent.h"
#include "Components/StorageComponent.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"

AStorageContainer::AStorageContainer()
{
	PrimaryActorTick.bCanEverTick = false;
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	SetRootComponent(Mesh);
	Mesh->SetCollisionProfileName(TEXT("BlockAll"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> DefaultMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (DefaultMesh.Succeeded()) Mesh->SetStaticMesh(DefaultMesh.Object);
	Storage = CreateDefaultSubobject<UStorageComponent>(TEXT("Storage"));
}

void AStorageContainer::Interact(AActor* Interactor, UPrimitiveComponent* HitComponent)
{
	if (APlayerCharacter* Player = Cast<APlayerCharacter>(Interactor)) Player->OpenStorage(Storage);
}
