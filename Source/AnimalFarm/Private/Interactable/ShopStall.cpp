#include "Interactable/ShopStall.h"

#include "Character/PlayerCharacter.h"
#include "Components/ShopComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Data/ItemCatalog.h"
#include "NPC/Shopkeeper.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"

AShopStall::AShopStall()
{
	PrimaryActorTick.bCanEverTick = false;
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	SetRootComponent(Mesh);
	Mesh->SetCollisionProfileName(TEXT("BlockAll"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> DefaultMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (DefaultMesh.Succeeded()) Mesh->SetStaticMesh(DefaultMesh.Object);
	Mesh->SetRelativeScale3D(FVector(2.0f, 1.0f, 1.0f));
	Shop = CreateDefaultSubobject<UShopComponent>(TEXT("Shop"));
	static ConstructorHelpers::FObjectFinder<UItemCatalog> DefaultCatalog(TEXT("/Game/_Main/Data/Items/DA_ItemCatalog.DA_ItemCatalog"));
	if (DefaultCatalog.Succeeded()) Shop->Catalog = DefaultCatalog.Object;
}

void AShopStall::Interact(AActor* Interactor, UPrimitiveComponent* HitComponent)
{
	APlayerCharacter* Player = Cast<APlayerCharacter>(Interactor);
	if (!Player) return;
	if (Shopkeeper) Shopkeeper->Greet(Player);
	else Player->OpenShop(Shop);
}
