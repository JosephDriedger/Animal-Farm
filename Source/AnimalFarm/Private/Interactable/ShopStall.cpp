#include "Interactable/ShopStall.h"

#include "Character/PlayerCharacter.h"
#include "Components/ShopComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Data/ItemCatalog.h"
#include "NPC/Shopkeeper.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	// Places a mesh so its rotated, scaled bounds are centred on Base in X and Y and rest on
	// Base.Z. The farm pack's meshes keep their pivots where they sat in the pack's layout, so
	// the pivot cannot be trusted.
	UStaticMeshComponent* AddPart(AShopStall* Stall, const TCHAR* Name, UStaticMesh* Mesh,
		const FVector& Base, const FRotator& Rotation, float Scale, bool bCollides)
	{
		UStaticMeshComponent* Part = Stall->CreateDefaultSubobject<UStaticMeshComponent>(Name);
		Part->SetupAttachment(Stall->GetRootComponent());
		Part->SetCollisionEnabled(bCollides ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
		if (bCollides) Part->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
		Part->SetGenerateOverlapEvents(false);
		Part->CanCharacterStepUpOn = ECB_No;
		Part->SetRelativeScale3D(FVector(Scale));
		Part->SetRelativeRotation(Rotation);
		FVector Offset = FVector::ZeroVector;
		if (Mesh)
		{
			Part->SetStaticMesh(Mesh);
			const FBox Box = Mesh->GetBoundingBox();
			FBox Turned(ForceInit);
			for (int32 Corner = 0; Corner < 8; ++Corner)
			{
				const FVector Point((Corner & 1) ? Box.Max.X : Box.Min.X, (Corner & 2) ? Box.Max.Y : Box.Min.Y,
					(Corner & 4) ? Box.Max.Z : Box.Min.Z);
				Turned += Rotation.RotateVector(Point * Scale);
			}
			Offset = FVector(Turned.GetCenter().X, Turned.GetCenter().Y, Turned.Min.Z);
		}
		Part->SetRelativeLocation(Base - Offset);
		Stall->Parts.Add(Part);
		return Part;
	}
}

AShopStall::AShopStall()
{
	PrimaryActorTick.bCanEverTick = false;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));

	// Stylized Farm Objects pack (CC BY 4.0) and the Nature Crops Pack (CC0), see the README credits.
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CrateMesh(TEXT("/Game/_Main/Environment/FarmProps/Crate.Crate"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> BoardMesh(TEXT("/Game/_Main/Environment/FarmProps/Crate_side_long.Crate_side_long"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> PostMesh(TEXT("/Game/_Main/Environment/FarmProps/Fence_plank_long.Fence_plank_long"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> WheatMesh(TEXT("/Game/_Main/Environment/Crops/SM_Wheat_Crop.SM_Wheat_Crop"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CarrotMesh(TEXT("/Game/_Main/Environment/Crops/SM_Carrot_Crop.SM_Carrot_Crop"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> BeetMesh(TEXT("/Game/_Main/Environment/Crops/SM_Beet_Crop.SM_Beet_Crop"));

	// The stall is 2 m long (X) and 1 m deep (Y), like the cube it replaces.
	const float Ground = -BaseHeight;
	const float CrateScale = 0.875f;
	const float CrateHeight = CrateMesh.Object ? CrateMesh.Object->GetBoundingBox().GetSize().Z * CrateScale : 43.0f;

	// Counter: two stacks of two crates.
	AddPart(this, TEXT("CrateLowerLeft"), CrateMesh.Object, FVector(-50.0f, 0.0f, Ground), FRotator::ZeroRotator, CrateScale, true);
	AddPart(this, TEXT("CrateLowerRight"), CrateMesh.Object, FVector(50.0f, 0.0f, Ground), FRotator::ZeroRotator, CrateScale, true);
	AddPart(this, TEXT("CrateUpperLeft"), CrateMesh.Object, FVector(-50.0f, 0.0f, Ground + CrateHeight), FRotator::ZeroRotator, CrateScale, true);
	AddPart(this, TEXT("CrateUpperRight"), CrateMesh.Object, FVector(50.0f, 0.0f, Ground + CrateHeight), FRotator::ZeroRotator, CrateScale, true);

	// Counter top: four boards laid flat across the crates.
	const float TopHeight = Ground + 2.0f * CrateHeight;
	const FRotator Flat(0.0f, 0.0f, 90.0f);
	const TCHAR* TopNames[] = { TEXT("Top0"), TEXT("Top1"), TEXT("Top2"), TEXT("Top3") };
	for (int32 Index = 0; Index < 4; ++Index)
	{
		AddPart(this, TopNames[Index], BoardMesh.Object, FVector(0.0f, -37.5f + 25.0f * Index, TopHeight), Flat, 1.05f, true);
	}

	// Posts at the four corners, and a plank roof on top.
	const float PostScale = 1.5f;
	const float PostHeight = PostMesh.Object ? PostMesh.Object->GetBoundingBox().GetSize().Z * PostScale : 211.0f;
	const TCHAR* PostNames[] = { TEXT("PostBackLeft"), TEXT("PostBackRight"), TEXT("PostFrontLeft"), TEXT("PostFrontRight") };
	for (int32 Index = 0; Index < 4; ++Index)
	{
		const FVector Corner((Index & 1) ? 112.0f : -112.0f, (Index & 2) ? 44.0f : -44.0f, Ground);
		AddPart(this, PostNames[Index], PostMesh.Object, Corner, FRotator::ZeroRotator, PostScale, true);
	}
	const TCHAR* RoofNames[] = { TEXT("Roof0"), TEXT("Roof1"), TEXT("Roof2"), TEXT("Roof3"), TEXT("Roof4") };
	for (int32 Index = 0; Index < 5; ++Index)
	{
		AddPart(this, RoofNames[Index], BoardMesh.Object, FVector(0.0f, -56.0f + 28.0f * Index, Ground + PostHeight), Flat, 1.2f, false);
	}

	// Produce on the counter.
	const float OnTop = TopHeight + 7.0f;
	AddPart(this, TEXT("Wheat"), WheatMesh.Object, FVector(-60.0f, 0.0f, OnTop), FRotator(0.0f, 30.0f, 0.0f), 0.6f, false);
	AddPart(this, TEXT("Carrot"), CarrotMesh.Object, FVector(5.0f, -10.0f, OnTop), FRotator(90.0f, 20.0f, 0.0f), 0.6f, false);
	AddPart(this, TEXT("Beet"), BeetMesh.Object, FVector(60.0f, 5.0f, OnTop), FRotator(90.0f, -15.0f, 0.0f), 0.8f, false);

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
