#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Misc/AutomationTest.h"
#include "Animals/AnimalPen.h"
#include "Components/BuildModeComponent.h"
#include "Core/FarmMenuSubsystem.h"
#include "Editor.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerStart.h"
#include "Interactable/ShopStall.h"
#include "Kismet/GameplayStatics.h"
#include "Placement/GridPlacement.h"
#include "Tests/AutomationCommon.h"
#include "Tests/AutomationEditorCommon.h"
#include "Tilemap/TileGrid.h"

// The base level (#34): a new farm on Lvl_Main starts in a small clearing in overgrown land,
// with the shop and the starter pen in it, and room left to build.

DEFINE_LATENT_AUTOMATION_COMMAND_ONE_PARAMETER(FBaseLevelCommand, FAutomationTestBase*, Test);
bool FBaseLevelCommand::Update()
{
	UWorld* World = GEditor ? GEditor->PlayWorld.Get() : nullptr;
	if (!World || !World->HasBegunPlay()) return false;
	APlayerController* PC = World->GetFirstPlayerController();
	ULocalPlayer* Local = PC ? PC->GetLocalPlayer() : nullptr;
	UFarmMenuSubsystem* Menus = Local ? Local->GetSubsystem<UFarmMenuSubsystem>() : nullptr;
	// The title opens a tick after play begins. Starting before that would put it over the game.
	if (!Menus || !Menus->IsOpen()) return false;
	Menus->StartNewGame();

	ATileGrid* Grid = Cast<ATileGrid>(UGameplayStatics::GetActorOfClass(World, ATileGrid::StaticClass()));
	AGridPlacement* Placement = Cast<AGridPlacement>(UGameplayStatics::GetActorOfClass(World, AGridPlacement::StaticClass()));
	AActor* Start = UGameplayStatics::GetActorOfClass(World, APlayerStart::StaticClass());
	AActor* Stall = UGameplayStatics::GetActorOfClass(World, AShopStall::StaticClass());
	AActor* Pen = UGameplayStatics::GetActorOfClass(World, AAnimalPen::StaticClass());
	if (!Test->TestNotNull(TEXT("The grid"), Grid) || !Test->TestNotNull(TEXT("The grid placement"), Placement)
		|| !Test->TestNotNull(TEXT("The player start"), Start) || !Test->TestNotNull(TEXT("The shop stall"), Stall)
		|| !Test->TestNotNull(TEXT("The starter pen"), Pen))
	{
		return true;
	}

	auto TypeAt = [Grid](const FVector& Location)
	{
		const FTileData* Tile = Grid->GetTile(Grid->WorldPositionToGrid(Location));
		return Tile ? static_cast<int32>(Tile->Type) : -1;
	};
	Test->TestEqual(TEXT("The player starts on cleared ground"), TypeAt(Start->GetActorLocation()), static_cast<int32>(PlaceholderTile));
	Test->TestEqual(TEXT("The shop stands in the clearing"), TypeAt(Stall->GetActorLocation()), static_cast<int32>(PlaceholderTile));
	Test->TestEqual(TEXT("So does the starter pen"), TypeAt(Pen->GetActorLocation()), static_cast<int32>(PlaceholderTile));
	Test->TestEqual(TEXT("Further out the land is overgrown"), TypeAt(Start->GetActorLocation() + FVector(Grid->CellSize * 10.0f, 0.0f, 0.0f)),
		static_cast<int32>(OvergrownTile));

	// The shop and the pen can't be built over.
	FBuildOption Farmland;
	Farmland.ID = TEXT("Farmland");
	Farmland.bIsPlot = true;
	FText Reason;
	Test->TestFalse(TEXT("Nothing goes on the shop stall"), Placement->CanPlace(Farmland, Grid->WorldPositionToGrid(Stall->GetActorLocation()), FIntPoint(1, 1), Reason));
	Test->TestFalse(TEXT("Nor on the starter pen"), Placement->CanPlace(Farmland, Grid->WorldPositionToGrid(Pen->GetActorLocation()), FIntPoint(1, 1), Reason));

	// And there is room for a first field.
	bool bRoom = false;
	for (int32 X = Grid->StartAreaMin.X; X <= Grid->StartAreaMax.X - 1 && !bRoom; ++X)
	{
		for (int32 Y = Grid->StartAreaMin.Y; Y <= Grid->StartAreaMax.Y - 1 && !bRoom; ++Y)
		{
			bRoom = Placement->CanPlace(Farmland, FIntPoint(X, Y), FIntPoint(2, 2), Reason);
		}
	}
	Test->TestTrue(TEXT("A 2x2 field fits in the clearing"), bRoom);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBaseLevelTest, "AnimalFarm.Level.BaseLevel",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FBaseLevelTest::RunTest(const FString& Parameters)
{
	AutomationOpenMap(TEXT("/Game/Lvl_Main"));
	ADD_LATENT_AUTOMATION_COMMAND(FBaseLevelCommand(this));
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	return true;
}

#endif
