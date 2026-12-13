#include "Interactable/OrderBoard.h"

#include "Buildings/FarmBuildingParts.h"
#include "Character/PlayerCharacter.h"
#include "Components/FarmOrdersComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

namespace OrderBoardShape
{
	// The board faces +X. Posts either side, the panel between them at chest height.
	const FVector PostSize(12.0f, 12.0f, 165.0f);
	const float PostSpread = 68.0f; // Each post's distance from the middle, along Y.
	const FVector BoardSize(6.0f, 130.0f, 80.0f);
	const float BoardMiddle = 110.0f;
	const FVector CapSize(14.0f, 160.0f, 8.0f);
	const FVector NoteSize(1.5f, 28.0f, 34.0f);
	const int32 NoteCount = 3;
}

AOrderBoard::AOrderBoard()
{
	using namespace OrderBoardShape;
	PrimaryActorTick.bCanEverTick = false;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	// The farm pack (Stylized Farm Objects, CC BY 4.0): fence posts, a plank and a fence panel.
	// The notes are engine cubes tinted like paper.
	static ConstructorHelpers::FObjectFinder<UStaticMesh> PostMesh(TEXT("/Game/_Main/Environment/FarmProps/Fence_post.Fence_post"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> PlankMesh(TEXT("/Game/_Main/Environment/FarmProps/Fence_plank_long.Fence_plank_long"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> PanelMesh(TEXT("/Game/_Main/Environment/FarmProps/Fence_dense.Fence_dense"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> ShapeMaterial(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	if (ShapeMaterial.Succeeded()) NoteMaterial = ShapeMaterial.Object;

	// The plank and the panel run along their own X; turn them to run along Y.
	const FQuat AlongY(FRotator(0.0f, 90.0f, 0.0f));
	for (int32 Side = 0; Side < 2; ++Side)
	{
		UStaticMeshComponent* Post = FarmBuildingParts::MakePart(this, *FString::Printf(TEXT("Post%d"), Side), RootComponent, PostMesh.Object, true);
		FarmBuildingParts::FitMesh(Post, PostSize, FVector(0.0f, Side == 0 ? -PostSpread : PostSpread, PostSize.Z * 0.5f));
		Frame.Add(Post);
	}
	UStaticMeshComponent* Cap = FarmBuildingParts::MakePart(this, TEXT("Cap"), RootComponent, PlankMesh.Object, false);
	FarmBuildingParts::FitMesh(Cap, FVector(CapSize.Y, CapSize.X, CapSize.Z), FVector(0.0f, 0.0f, PostSize.Z + CapSize.Z * 0.5f), AlongY);
	Frame.Add(Cap);

	Board = FarmBuildingParts::MakePart(this, TEXT("Board"), RootComponent, PanelMesh.Object, true);
	FarmBuildingParts::FitMesh(Board, FVector(BoardSize.Y, BoardSize.X, BoardSize.Z), FVector(0.0f, 0.0f, BoardMiddle), AlongY);

	for (int32 Index = 0; Index < NoteCount; ++Index)
	{
		const float Y = (Index - (NoteCount - 1) * 0.5f) * 38.0f;
		const float Tilt = Index == 1 ? 0.0f : (Index == 0 ? -5.0f : 4.0f);
		UStaticMeshComponent* Note = FarmBuildingParts::MakePart(this, *FString::Printf(TEXT("Note%d"), Index), RootComponent, CubeMesh.Object, false);
		FarmBuildingParts::FitMesh(Note, NoteSize, FVector(BoardSize.X * 0.5f + NoteSize.X * 0.5f + 0.5f, Y, BoardMiddle + (Index == 1 ? 4.0f : -2.0f)), FQuat(FRotator(0.0f, 0.0f, Tilt)));
		Notes.Add(Note);
	}
}

void AOrderBoard::BeginPlay()
{
	Super::BeginPlay();
	if (NoteMaterial)
	{
		UMaterialInstanceDynamic* Paper = UMaterialInstanceDynamic::Create(NoteMaterial, this);
		Paper->SetVectorParameterValue(TEXT("Color"), NoteColor);
		for (UStaticMeshComponent* Note : Notes) Note->SetMaterial(0, Paper);
	}
	ShowNotes(0);
	WatchPlayerOrders();
	if (!WatchedOrders) GetWorldTimerManager().SetTimer(WatchTimer, FTimerDelegate::CreateUObject(this, &AOrderBoard::WatchPlayerOrders), 0.5f, true);
}

void AOrderBoard::WatchPlayerOrders()
{
	if (WatchedOrders) return;
	const APlayerController* PC = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;
	UFarmOrdersComponent* Orders = PC ? UFarmOrdersComponent::Find(PC->GetPawn()) : nullptr;
	if (!Orders) return;
	WatchedOrders = Orders;
	Orders->OnOrdersChanged.AddUniqueDynamic(this, &AOrderBoard::RefreshNotes);
	GetWorldTimerManager().ClearTimer(WatchTimer);
	RefreshNotes();
}

void AOrderBoard::RefreshNotes()
{
	ShowNotes(WatchedOrders ? WatchedOrders->GetOrders().Num() : 0);
}

void AOrderBoard::ShowNotes(int32 Count)
{
	for (int32 Index = 0; Index < Notes.Num(); ++Index)
	{
		if (Notes[Index]) Notes[Index]->SetVisibility(Index < Count);
	}
}

int32 AOrderBoard::GetShownNotes() const
{
	int32 Shown = 0;
	for (const UStaticMeshComponent* Note : Notes) Shown += Note && Note->IsVisible() ? 1 : 0;
	return Shown;
}

void AOrderBoard::Interact(AActor* Interactor, UPrimitiveComponent* HitComponent)
{
	if (APlayerCharacter* Player = Cast<APlayerCharacter>(Interactor)) Player->OpenOrders();
}
