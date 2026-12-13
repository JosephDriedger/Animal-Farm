#include "Buildings/ShippingCart.h"

#include "Audio/FarmAudioSubsystem.h"
#include "Character/PlayerCharacter.h"
#include "Components/CurrencyComponent.h"
#include "Components/FarmProgressComponent.h"
#include "Components/FirstDayGuideComponent.h"
#include "Components/ShopComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/StorageComponent.h"
#include "Data/ItemDataAsset.h"
#include "Engine/CollisionProfile.h"
#include "Engine/StaticMesh.h"
#include "Environment/FarmDayCycleSubsystem.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

#define LOCTEXT_NAMESPACE "ShippingCart"

AShippingCart::FOnShipped AShippingCart::OnShipped;

namespace
{
	// Scales Mesh to Size and centres it on Centre, as a relative transform.
	void FitMesh(UStaticMeshComponent* Component, const FVector& Size, const FVector& Centre, const FRotator& Rotation = FRotator::ZeroRotator)
	{
		const UStaticMesh* Mesh = Component ? Component->GetStaticMesh() : nullptr;
		if (!Mesh) return;
		const FBox Bounds = Mesh->GetBoundingBox();
		const FVector MeshSize = Bounds.GetSize();
		const FVector Scale(Size.X / FMath::Max(MeshSize.X, 1.0), Size.Y / FMath::Max(MeshSize.Y, 1.0), Size.Z / FMath::Max(MeshSize.Z, 1.0));
		Component->SetRelativeScale3D(Scale);
		Component->SetRelativeRotation(Rotation);
		Component->SetRelativeLocation(Centre - Rotation.RotateVector(Bounds.GetCenter() * Scale));
	}

	UStaticMeshComponent* MakePart(AActor* Owner, FName Name, USceneComponent* Parent, UStaticMesh* Mesh, bool bBlocks)
	{
		UStaticMeshComponent* Part = Owner->CreateDefaultSubobject<UStaticMeshComponent>(Name);
		Part->SetupAttachment(Parent);
		Part->SetCollisionProfileName(bBlocks ? UCollisionProfile::BlockAll_ProfileName : UCollisionProfile::NoCollision_ProfileName);
		Part->CanCharacterStepUpOn = ECB_No;
		if (Mesh) Part->SetStaticMesh(Mesh);
		return Part;
	}

	// The cart's shape on its 2x1 foundation: a box on two wheels with a handle out the front.
	const FVector BoxSize(140.0f, 80.0f, 50.0f);
	const float WheelDiameter = 56.0f;
}

AShippingCart::AShippingCart()
{
	PrimaryActorTick.bCanEverTick = false;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	Storage = CreateDefaultSubobject<UStorageComponent>(TEXT("Storage"));
	Storage->SetDefaultCapacity(12);
	Storage->StorageName = LOCTEXT("Name", "Shipping Cart");

	// The farm pack's crate and plank (Stylized Farm Objects, CC BY 4.0) for the box and
	// handle; plain engine cylinders, stained dark, for the wheels.
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CrateMesh(TEXT("/Game/_Main/Environment/FarmProps/Crate.Crate"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> PlankMesh(TEXT("/Game/_Main/Environment/FarmProps/Fence_plank_long.Fence_plank_long"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> ShapeMaterial(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	if (ShapeMaterial.Succeeded()) WheelMaterial = ShapeMaterial.Object;

	Body = MakePart(this, TEXT("Body"), RootComponent, CrateMesh.Object, true);
	FitMesh(Body, BoxSize, FVector(-15.0f, 0.0f, WheelDiameter * 0.45f + BoxSize.Z * 0.5f));

	// Wheels stand on the ground at either side, their axle across the cart.
	const FRotator Upright(0.0f, 0.0f, 90.0f);
	LeftWheel = MakePart(this, TEXT("LeftWheel"), RootComponent, CylinderMesh.Object, false);
	FitMesh(LeftWheel, FVector(WheelDiameter, WheelDiameter, 10.0f), FVector(-15.0f, -BoxSize.Y * 0.5f - 6.0f, WheelDiameter * 0.5f), Upright);
	RightWheel = MakePart(this, TEXT("RightWheel"), RootComponent, CylinderMesh.Object, false);
	FitMesh(RightWheel, FVector(WheelDiameter, WheelDiameter, 10.0f), FVector(-15.0f, BoxSize.Y * 0.5f + 6.0f, WheelDiameter * 0.5f), Upright);

	// The handle runs out the front and slopes down to rest near the ground.
	Handle = MakePart(this, TEXT("Handle"), RootComponent, PlankMesh.Object, false);
	FitMesh(Handle, FVector(60.0f, 10.0f, 8.0f), FVector(78.0f, 0.0f, WheelDiameter * 0.45f + 12.0f), FRotator(-20.0f, 0.0f, 0.0f));
}

void AShippingCart::BeginPlay()
{
	Super::BeginPlay();
	if (WheelMaterial)
	{
		UMaterialInstanceDynamic* Stain = UMaterialInstanceDynamic::Create(WheelMaterial, this);
		Stain->SetVectorParameterValue(TEXT("Color"), WheelColor);
		LeftWheel->SetMaterial(0, Stain);
		RightWheel->SetMaterial(0, Stain);
	}
	if (UFarmDayCycleSubsystem* Cycle = UFarmDayCycleSubsystem::Get(this)) Cycle->OnNewDay.AddDynamic(this, &AShippingCart::HandleNewDay);
}

void AShippingCart::EndPlay(const EEndPlayReason::Type Reason)
{
	if (UFarmDayCycleSubsystem* Cycle = UFarmDayCycleSubsystem::Get(this)) Cycle->OnNewDay.RemoveDynamic(this, &AShippingCart::HandleNewDay);
	Super::EndPlay(Reason);
}

void AShippingCart::Interact(AActor* Interactor, UPrimitiveComponent* HitComponent)
{
	if (APlayerCharacter* Player = Cast<APlayerCharacter>(Interactor)) Player->OpenStorage(Storage);
}

bool AShippingCart::CanShip(const UItemDataAsset* Item)
{
	if (!Item) return false;
	const FItemData Data = Item->GetItemData();
	const bool bShopBuys = Data.ItemType == EItemType::Crop || Data.ItemType == EItemType::GrownAnimal || Data.ItemType == EItemType::AnimalProduct
		|| Data.ItemType == EItemType::Goods;
	return bShopBuys && Data.SellPrice > 0;
}

FShipment AShippingCart::GetPendingShipment() const
{
	FShipment Pending;
	if (!Storage) return Pending;
	for (const FInventoryStack& Stack : Storage->GetSlots())
	{
		if (!CanShip(Stack.Item) || Stack.Quantity <= 0) continue;
		Pending.Items += Stack.Quantity;
		Pending.Money += UShopComponent::GetSellTotal(Stack.Item, Stack.Quantity);
	}
	return Pending;
}

FShipment AShippingCart::Ship(AActor* Seller)
{
	FShipment Sold;
	UCurrencyComponent* Wallet = Seller ? Seller->FindComponentByClass<UCurrencyComponent>() : nullptr;
	if (!Storage || !Wallet) return Sold;
	const TArray<FInventoryStack> Slots = Storage->GetSlots();
	for (int32 Index = 0; Index < Slots.Num(); ++Index)
	{
		const FInventoryStack& Stack = Slots[Index];
		if (!CanShip(Stack.Item) || Stack.Quantity <= 0) continue;
		const int64 Total = UShopComponent::GetSellTotal(Stack.Item, Stack.Quantity);
		if (!Storage->RemoveFromSlot(Index, Stack.Quantity)) continue;
		Sold.Items += Stack.Quantity;
		Sold.Money += Total;
	}
	if (Sold.IsEmpty()) return Sold;
	Wallet->AddMoney(Sold.Money);
	UFarmProgressComponent::ReportMoneyEarned(Seller, Sold.Money);
	UFirstDayGuideComponent::Report(Seller, EGuideStep::Sell);
	UFarmAudioSubsystem::Play(this, EFarmSound::Sell);
	OnShipped.Broadcast(this, Sold);
	return Sold;
}

void AShippingCart::HandleNewDay(int32 Day)
{
	Ship(UGameplayStatics::GetPlayerPawn(this, 0));
}

#undef LOCTEXT_NAMESPACE
