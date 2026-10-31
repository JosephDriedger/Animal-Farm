// Fill out your copyright notice in the Description page of Project Settings.


#include "Interactable/ItemPickup.h"

#include "Components/CurrencyComponent.h"
#include "Components/InventoryComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"


// Sets default values
AItemPickup::AItemPickup()
{
	PrimaryActorTick.bCanEverTick = false;

	PickupMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PickupMesh"));
	RootComponent = PickupMesh;
	PickupMesh->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);

	CollectionSphere = CreateDefaultSubobject<USphereComponent>(TEXT("CollectionSphere"));
	CollectionSphere->SetupAttachment(RootComponent);
	CollectionSphere->SetSphereRadius(75.0f);
	CollectionSphere->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);
}

// Called when the game starts or when spawned
void AItemPickup::BeginPlay()
{
	Super::BeginPlay();

	CollectionSphere->OnComponentBeginOverlap.AddDynamic(this, &AItemPickup::OnCollectionSphereBeginOverlap);
}

void AItemPickup::Interact(AActor* Interactor, UPrimitiveComponent* HitComponent)
{
	Collect(Interactor);
}

void AItemPickup::OnCollectionSphereBeginOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
                                                  UPrimitiveComponent* OtherComp, int32 OtherBodyIndex,
                                                  bool bFromSweep, const FHitResult& SweepResult)
{
	Collect(OtherActor);
}

bool AItemPickup::Collect(AActor* Collector)
{
	if (!Collector) return false;

	bool bAnyCollected = false;

	if (MoneyValue > 0)
	{
		if (UCurrencyComponent* Currency = Collector->FindComponentByClass<UCurrencyComponent>())
		{
			Currency->AddMoney(MoneyValue);
			MoneyValue = 0;
			bAnyCollected = true;
		}
	}

	if (Item && Quantity > 0)
	{
		if (UInventoryComponent* Inventory = Collector->FindComponentByClass<UInventoryComponent>())
		{
			while (Quantity > 0 && Inventory->AddItem(Item))
			{
				--Quantity;
				bAnyCollected = true;
			}
		}
	}

	if (MoneyValue <= 0 && Quantity <= 0)
	{
		Destroy();
	}

	return bAnyCollected;
}
