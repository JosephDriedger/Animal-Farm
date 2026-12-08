#include "Interactable/ItemPickup.h"

#include "Audio/FarmAudioSubsystem.h"
#include "Components/CurrencyComponent.h"
#include "Components/FirstDayGuideComponent.h"
#include "Components/InventoryComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Data/ItemDataAsset.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Pawn.h"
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
	CollectionSphere = CreateDefaultSubobject<USphereComponent>(TEXT("CollectionSphere"));
	CollectionSphere->SetupAttachment(Collision);
	CollectionSphere->InitSphereRadius(75.0f);
	CollectionSphere->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
	CollectionSphere->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);
	CollectionSphere->SetGenerateOverlapEvents(true);
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(Collision);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mesh->SetRelativeScale3D(FVector(0.35f));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> DefaultMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (DefaultMesh.Succeeded()) Mesh->SetStaticMesh(DefaultMesh.Object);
}

void AItemPickup::BeginPlay()
{
	Super::BeginPlay();
	CollectionSphere->OnComponentBeginOverlap.AddUniqueDynamic(this, &AItemPickup::OnCollectionOverlap);
	ApplyItemMesh();
}

void AItemPickup::ApplyItemMesh()
{
	UStaticMesh* WorldMesh = IsValid(Item) ? Item->WorldMesh.Get() : nullptr;
	if (!WorldMesh || !Mesh) return;
	Mesh->SetStaticMesh(WorldMesh);
	// Fit the model to the same size as the old cube and centre it on the pickup.
	const FBoxSphereBounds Bounds = WorldMesh->GetBounds();
	const float Largest = FMath::Max(Bounds.BoxExtent.GetMax() * 2.0f, 1.0f);
	const float Scale = PickupSize / Largest;
	Mesh->SetRelativeScale3D(FVector(Scale));
	Mesh->SetRelativeLocation(-Bounds.Origin * Scale);
}

void AItemPickup::Interact(AActor* Interactor, UPrimitiveComponent* HitComponent)
{
	Collect(Interactor);
}

void AItemPickup::OnCollectionOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	// Only pawns collect by contact, so stray physics actors never trigger it.
	if (bCollectOnOverlap && Cast<APawn>(OtherActor)) Collect(OtherActor);
}

bool AItemPickup::Collect(AActor* Collector)
{
	if (!IsValid(Collector) || IsActorBeingDestroyed()) return false;
	bool bCollected = false;
	bool bCollectedMoney = false;
	if (MoneyValue > 0)
	{
		UCurrencyComponent* Wallet = Collector->FindComponentByClass<UCurrencyComponent>();
		if (Wallet && Wallet->AddMoney(MoneyValue))
		{
			MoneyValue = 0;
			bCollected = true;
			bCollectedMoney = true;
		}
	}
	if (IsValid(Item) && Quantity > 0)
	{
		if (UInventoryComponent* Inventory = Collector->FindComponentByClass<UInventoryComponent>())
		{
			const int32 Added = Inventory->AddItems(Item, Quantity);
			Quantity -= Added;
			bCollected |= Added > 0;
			if (Added > 0 && Item->GetItemData().ItemType == EItemType::BuildingMaterial)
			{
				UFirstDayGuideComponent::Report(Collector, EGuideStep::PickUpMaterials);
			}
		}
	}
	if (bCollected)
	{
		UFarmAudioSubsystem::PlayAtLocation(this, bCollectedMoney ? EFarmSound::Coin : EFarmSound::PickUp, GetActorLocation());
	}
	const bool bItemsLeft = IsValid(Item) && Quantity > 0;
	if (MoneyValue <= 0 && !bItemsLeft) Destroy();
	return bCollected;
}
