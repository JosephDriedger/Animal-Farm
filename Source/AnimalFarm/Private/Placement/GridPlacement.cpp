#include "Placement/GridPlacement.h"

#include "Components/FarmMilestonesComponent.h"
#include "Animals/AnimalPen.h"
#include "Animals/FarmAnimal.h"
#include "Components/StorageComponent.h"
#include "Buildings/FarmBuildingModel.h"
#include "Buildings/FarmDecoration.h"
#include "Buildings/FarmGreenhouse.h"
#include "Buildings/FarmRoad.h"
#include "Buildings/FarmSprinkler.h"
#include "Buildings/FeedTrough.h"
#include "Buildings/CheesePress.h"
#include "Buildings/Loom.h"
#include "Buildings/Mill.h"
#include "Buildings/ShippingCart.h"
#include "Buildings/Warehouse.h"
#include "Components/BuildModeComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Interactable/ShopStall.h"
#include "Interactable/StorageContainer.h"
#include "NPC/Shopkeeper.h"
#include "NPC/FarmhandWorkstation.h"
#include "Tilemap/TileGrid.h"
#include "UObject/ConstructorHelpers.h"

#define LOCTEXT_NAMESPACE "FarmPlacement"

namespace GridPlacement
{
	const FName Farmland(TEXT("Farmland"));
	const FName AnimalPen(TEXT("AnimalPen"));
	const FName Barn(TEXT("BarnBlueprint"));
	const FName Warehouse(TEXT("WarehouseBlueprint"));
	const FName ShippingCart(TEXT("ShippingCartBlueprint"));
	const FName Mill(TEXT("MillBlueprint"));
	const FName CheesePress(TEXT("CheesePressBlueprint"));
	const FName Loom(TEXT("LoomBlueprint"));
	const FName Workstation(TEXT("FarmhandWorkstationBlueprint"));
	const FName Sprinkler(TEXT("SprinklerBlueprint"));
	const FName FeedTrough(TEXT("FeedTroughBlueprint"));
	const FName Greenhouse(TEXT("GreenhouseBlueprint"));
	const FName CobblestoneRoad(TEXT("CobblestoneRoad"));
	const FName GravelPath(TEXT("GravelPath"));

	// The finished models (Quaternius farm buildings and Kenney's fantasy town props, both
	// CC0) and which build option each dresses. Yaw 90 turns a model's front to the camera.
	struct FModelSpec
	{
		const TCHAR* ID;
		TArray<const TCHAR*> Parts;
		float Yaw;
		float MaxScale;
		TSubclassOf<AActor> Class;
		// Where each part sits in model space, for loose props (see FFarmBuildingModel::Offsets).
		TArray<FVector> Offsets;
	};

	const TCHAR* const Farm = TEXT("/Game/_Main/Environment/Buildings/Farm/");
	const TCHAR* const Decor = TEXT("/Game/_Main/Environment/Decor/");
	const TCHAR* const Workshop = TEXT("/Game/_Main/Environment/Buildings/Workshop/");

	TArray<FModelSpec> ModelSpecs()
	{
		const TSubclassOf<AActor> Decoration = AFarmDecoration::StaticClass();
		return {
			{ TEXT("BarnBlueprint"), { TEXT("F:Barn"), TEXT("F:Barn_Door"), TEXT("F:Barn_Door2"), TEXT("F:Barn_Window"), TEXT("F:Barn_Window2") }, 90.0f, 100.0f, nullptr },
			{ TEXT("WarehouseBlueprint"), { TEXT("F:BigBarn"), TEXT("F:BigBarn_Door"), TEXT("F:BigBarn_Door2"), TEXT("F:BigBarn_Window"), TEXT("F:BigBarn_Window2") }, 90.0f, 100.0f, nullptr },
			{ TEXT("MillBlueprint"), { TEXT("F:Windmill"), TEXT("F:Windmill_Blades") }, 90.0f, 100.0f, nullptr },
			{ TEXT("ShippingCartBlueprint"), { TEXT("D:cart"), TEXT("D:cart-wheel-left"), TEXT("D:cart-wheel-right") }, 90.0f, 1.4f, nullptr },
			{ TEXT("CheesePressBlueprint"), { TEXT("W:Barrel_Holder") }, 90.0f, 1.3f, nullptr },
			{ TEXT("SprinklerBlueprint"), { TEXT("W:Sprinkler") }, 90.0f, 1.5f, nullptr },
			{ TEXT("LoomBlueprint"), { TEXT("W:Table_Large"), TEXT("W:Rope_1"), TEXT("W:Rope_2") }, 0.0f, 1.3f, nullptr,
				{ FVector::ZeroVector, FVector(-70.0f, 0.0f, 84.0f), FVector(60.0f, 5.0f, 81.0f) } },
			{ TEXT("FeedTroughBlueprint"), { TEXT("W:FarmCrate_Empty"), TEXT("W:FarmCrate_Empty"), TEXT("W:FarmCrate_Empty") }, 0.0f, 1.6f, nullptr,
				{ FVector(-75.0f, 0.0f, 0.0f), FVector::ZeroVector, FVector(75.0f, 0.0f, 0.0f) } },
			{ TEXT("FarmhandWorkstationBlueprint"), { TEXT("W:Workbench"), TEXT("W:Workbench_Drawers"), TEXT("W:Bucket_Wooden_1") }, 0.0f, 1.3f, nullptr,
				{ FVector::ZeroVector, FVector::ZeroVector, FVector(135.0f, 10.0f, 0.0f) } },
			{ TEXT("DecorLantern"), { TEXT("D:lantern") }, 0.0f, 1.0f, Decoration },
			{ TEXT("DecorBench"), { TEXT("D:stall-bench") }, 0.0f, 1.3f, Decoration },
			{ TEXT("DecorHedge"), { TEXT("D:hedge-large") }, 0.0f, 1.0f, Decoration },
			{ TEXT("DecorTree"), { TEXT("D:tree-high-round") }, 0.0f, 1.2f, Decoration },
			{ TEXT("DecorRock"), { TEXT("D:rock-large") }, 0.0f, 1.0f, Decoration },
			{ TEXT("DecorFountain"), { TEXT("D:fountain-round"), TEXT("D:fountain-center"), TEXT("D:fountain-water") }, 0.0f, 1.0f, Decoration },
			{ TEXT("DecorWell"), { TEXT("F:Well") }, 90.0f, 100.0f, Decoration },
			{ TEXT("DecorChickenCoop"), { TEXT("F:ChickenCoop") }, 90.0f, 100.0f, Decoration },
			{ TEXT("DecorWaterTower"), { TEXT("F:WaterTower") }, 90.0f, 100.0f, Decoration },
			{ TEXT("DecorSilo"), { TEXT("F:Silo") }, 90.0f, 100.0f, Decoration },
			{ TEXT("DecorWindPump"), { TEXT("F:TowerWindmill"), TEXT("F:TowerWindmill_Blades") }, 90.0f, 100.0f, Decoration },
			{ TEXT("DecorShed"), { TEXT("F:Small_Barn"), TEXT("F:Small_Barn_Door"), TEXT("F:SmallBarn_Window"), TEXT("F:SmallBarn_Window2") }, 90.0f, 100.0f, Decoration },
		};
	}

	EPlotType PlotTypeFor(FName ID)
	{
		if (ID == Farmland) return Field;
		// A greenhouse is farmland under glass.
		if (ID == Greenhouse) return Field;
		if (ID == AnimalPen) return Pasture;
		return Building;
	}
}

AGridPlacement::AGridPlacement()
{
	PrimaryActorTick.bCanEverTick = false;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	static ConstructorHelpers::FClassFinder<AActor> PenClass(TEXT("/Game/_Main/Blueprints/Animals/BP_AnimalPen"));
	PlacedClasses.Add(GridPlacement::AnimalPen, PenClass.Succeeded() ? PenClass.Class : TSubclassOf<AActor>(AAnimalPen::StaticClass()));
	static ConstructorHelpers::FClassFinder<AActor> WorkstationClass(TEXT("/Game/_Main/Blueprints/NPC/BP_FarmhandWorkstation"));
	PlacedClasses.Add(GridPlacement::Workstation, WorkstationClass.Succeeded() ? WorkstationClass.Class : TSubclassOf<AActor>(AFarmhandWorkstation::StaticClass()));
	PlacedClasses.Add(GridPlacement::Barn, AStorageContainer::StaticClass());
	PlacedClasses.Add(GridPlacement::Warehouse, AWarehouse::StaticClass());
	PlacedClasses.Add(GridPlacement::ShippingCart, AShippingCart::StaticClass());
	PlacedClasses.Add(GridPlacement::Mill, AMill::StaticClass());
	PlacedClasses.Add(GridPlacement::CheesePress, ACheesePress::StaticClass());
	PlacedClasses.Add(GridPlacement::Loom, ALoom::StaticClass());
	// Automation (#33): sprinklers water the crops around them, troughs feed the pens beside them.
	PlacedClasses.Add(GridPlacement::Sprinkler, AFarmSprinkler::StaticClass());
	PlacedClasses.Add(GridPlacement::FeedTrough, AFeedTrough::StaticClass());
	PlacedClasses.Add(GridPlacement::Greenhouse, AFarmGreenhouse::StaticClass());

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Crate(TEXT("/Game/_Main/Environment/FarmProps/Crate.Crate"));
	if (Crate.Succeeded()) BarnMesh = Crate.Object;

	for (const GridPlacement::FModelSpec& Spec : GridPlacement::ModelSpecs())
	{
		FFarmBuildingModel Model;
		Model.Yaw = Spec.Yaw;
		Model.MaxScale = Spec.MaxScale;
		Model.Offsets = Spec.Offsets;
		for (const TCHAR* Part : Spec.Parts)
		{
			// "F:" parts are farm buildings, "D:" decor props, "W:" workshop props.
			const FString Name(Part + 2);
			const TCHAR* Dir = Part[0] == TEXT('F') ? GridPlacement::Farm : Part[0] == TEXT('W') ? GridPlacement::Workshop : GridPlacement::Decor;
			const FString Path = FString(Dir) + Name + TEXT(".") + Name;
			ConstructorHelpers::FObjectFinder<UStaticMesh> Mesh(*Path);
			if (Mesh.Succeeded()) Model.Parts.Add(Mesh.Object);
		}
		if (!Model.IsValid()) continue;
		Models.Add(Spec.ID, Model);
		if (Spec.Class) PlacedClasses.Add(Spec.ID, Spec.Class);
	}

	PlacedClasses.Add(GridPlacement::CobblestoneRoad, AFarmRoad::StaticClass());
	PlacedClasses.Add(GridPlacement::GravelPath, AFarmRoad::StaticClass());
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Cobbles(TEXT("/Game/_Main/Environment/Roads/M_RoadCobblestone.M_RoadCobblestone"));
	if (Cobbles.Succeeded()) RoadSurfaces.Add(GridPlacement::CobblestoneRoad, Cobbles.Object);
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Gravel(TEXT("/Game/_Main/Environment/Roads/M_RoadGravel.M_RoadGravel"));
	if (Gravel.Succeeded()) RoadSurfaces.Add(GridPlacement::GravelPath, Gravel.Object);
}

void AGridPlacement::BeginPlay()
{
	Super::BeginPlay();
	if (!Grid) Grid = ResolveGrid();
}

ATileGrid* AGridPlacement::ResolveGrid() const
{
	if (Grid) return Grid;
	if (UWorld* World = GetWorld())
	{
		for (TActorIterator<ATileGrid> It(World); It; ++It) return *It;
	}
	return nullptr;
}

float AGridPlacement::GetCellSize() const
{
	const ATileGrid* Found = ResolveGrid();
	return Found ? Found->CellSize : 100.0f;
}

FIntPoint AGridPlacement::WorldToCell(const FVector& Location) const
{
	const ATileGrid* Found = ResolveGrid();
	return Found ? Found->WorldPositionToGrid(Location) : FIntPoint::ZeroValue;
}

FVector AGridPlacement::CellToWorld(FIntPoint Cell) const
{
	const ATileGrid* Found = ResolveGrid();
	if (!Found) return FVector::ZeroVector;
	FVector World = Found->GridToWorldPosition(Cell);
	World.Z = Found->GetSurfaceHeight(Cell);
	return World;
}

EFarmTileState AGridPlacement::GetTileState(FIntPoint Cell) const
{
	const ATileGrid* Found = ResolveGrid();
	const FTileData* Tile = Found ? Found->GetTile(Cell) : nullptr;
	if (!Tile) return EFarmTileState::None;
	return Tile->Type == OvergrownTile ? EFarmTileState::Overgrown : EFarmTileState::Cleared;
}

bool AGridPlacement::ClearTile(FIntPoint Cell, AActor* ByWhom)
{
	ATileGrid* Found = ResolveGrid();
	return Found && Found->ClearAt(Cell);
}

bool AGridPlacement::CanPlace(const FBuildOption& Option, FIntPoint Origin, FIntPoint Size, FText& OutReason) const
{
	const ATileGrid* Found = ResolveGrid();
	if (!Found || Size.X < 1 || Size.Y < 1)
	{
		OutReason = LOCTEXT("NoSize", "Nothing to place");
		return false;
	}
	if (!Option.bIsPlot && !PlacedClasses.Contains(Option.ID))
	{
		OutReason = LOCTEXT("NotYet", "This building isn't available yet");
		return false;
	}
	for (int32 X = 0; X < Size.X; ++X)
	{
		for (int32 Y = 0; Y < Size.Y; ++Y)
		{
			const FIntPoint Cell = Origin + FIntPoint(X, Y);
			const FTileData* Tile = Found->GetTile(Cell);
			if (!Tile)
			{
				OutReason = LOCTEXT("Outside", "Outside the farm");
				return false;
			}
			if (Tile->Type == OvergrownTile)
			{
				OutReason = LOCTEXT("Overgrown", "Tiles are overgrown: clear them with the hoe");
				return false;
			}
			if (Tile->Type != PlaceholderTile || GetOccupant(Cell))
			{
				OutReason = LOCTEXT("Occupied", "Something is already here");
				return false;
			}
		}
	}
	if (IsTakenByLevel(Origin, Size, OutReason)) return false;
	OutReason = FText::GetEmpty();
	return true;
}

bool AGridPlacement::IsTakenByLevel(FIntPoint Origin, FIntPoint Size, FText& OutReason) const
{
	UWorld* World = GetWorld();
	if (!World) return false;
	// The footprint as a flat box, pulled in a little so touching edges don't count.
	const float Cell = GetCellSize();
	const FVector2D Low(FarmPlacement::FootprintCentre(*this, Origin, Size) - FVector(Size.X, Size.Y, 0.0f) * Cell * 0.5f);
	const FBox2D Footprint(Low + FVector2D(1.0f, 1.0f), Low + FVector2D(Size.X, Size.Y) * Cell - FVector2D(1.0f, 1.0f));

	for (TActorIterator<AAnimalPen> It(World); It; ++It)
	{
		const AAnimalPen* Pen = *It;
		const bool bOurs = Buildings.ContainsByPredicate([Pen](const FPlacedBuilding& Building) { return Building.Actor.Get() == Pen; });
		if (!bOurs && Pen->GetArea().Intersect(Footprint))
		{
			OutReason = LOCTEXT("LevelPen", "A pen is already here");
			return true;
		}
	}
	auto Covers = [&Footprint](const AActor* Actor)
	{
		const FBox Bounds = Actor->GetComponentsBoundingBox(false);
		return Bounds.IsValid && FBox2D(FVector2D(Bounds.Min), FVector2D(Bounds.Max)).Intersect(Footprint);
	};
	for (TActorIterator<AShopStall> It(World); It; ++It)
	{
		if (Covers(*It))
		{
			OutReason = LOCTEXT("ShopHere", "The shop stands here");
			return true;
		}
	}
	for (TActorIterator<AShopkeeper> It(World); It; ++It)
	{
		if (Covers(*It))
		{
			OutReason = LOCTEXT("ShopkeeperHere", "The shopkeeper stands here");
			return true;
		}
	}
	return false;
}

AActor* AGridPlacement::Place(const FBuildOption& Option, FIntPoint Origin, FIntPoint Size)
{
	FText Reason;
	ATileGrid* Found = ResolveGrid();
	if (!Found || !CanPlace(Option, Origin, Size, Reason)) return nullptr;
	FPlotData* Plot = Found->CreatePlot(Origin, Origin + Size - FIntPoint(1, 1), GridPlacement::PlotTypeFor(Option.ID));
	if (!Plot) return nullptr;
	// The grid saves this with the plot, so a loaded greenhouse keeps its crops under glass.
	if (Option.ID == GridPlacement::Greenhouse) Found->SetUnderGlass(Origin, true);
	// Roads and modelled buildings stand on plain earth; the model shows where the building is.
	if (Models.Contains(Option.ID) || RoadSurfaces.Contains(Option.ID)) Found->SetNoFoundation(Origin, true);

	// Farmland is only tiles; everything else gets an actor on top.
	AActor* Placed = SpawnBuilding(Option.ID, Origin, Size);
	if (Placed) UFarmMilestonesComponent::Report(this, EFarmStat::BuildingsPlaced);
	return Placed ? Placed : Found;
}

AActor* AGridPlacement::RestoreBuilding(FName ID, FIntPoint Origin, FIntPoint Size)
{
	// The loaded grid already has the building's plot, so only the actor comes back.
	return SpawnBuilding(ID, Origin, Size);
}

TArray<AGridPlacement::FPlacedBuilding> AGridPlacement::GetPlacedBuildings() const
{
	TArray<FPlacedBuilding> Result;
	for (const FPlacedBuilding& Building : Buildings)
	{
		if (Building.Actor.IsValid()) Result.Add(Building);
	}
	return Result;
}

void AGridPlacement::RemoveAllBuildings()
{
	// Leaves the grid alone: a load replaces the plots along with everything else.
	for (const FPlacedBuilding& Building : Buildings)
	{
		if (AActor* Actor = Building.Actor.Get()) Actor->Destroy();
	}
	Buildings.Reset();
	Occupants.Reset();
}

AActor* AGridPlacement::SpawnBuilding(FName ID, FIntPoint Origin, FIntPoint Size)
{
	const TSubclassOf<AActor>* Class = PlacedClasses.Find(ID);
	if (!Class || !*Class || !GetWorld() || Size.X < 1 || Size.Y < 1) return nullptr;

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	const FVector Centre = FarmPlacement::FootprintCentre(*this, Origin, Size);
	AActor* Placed = GetWorld()->SpawnActor<AActor>(*Class, Centre, FRotator::ZeroRotator, Params);
	if (!Placed) return nullptr;

	const float Cell = GetCellSize();
	if (AAnimalPen* Pen = Cast<AAnimalPen>(Placed))
	{
		Pen->SetHalfSize(FVector2D(Size.X, Size.Y) * Cell * 0.5f);
		Pen->FaceGateTowardFarm();
	}
	else if (AFarmGreenhouse* House = Cast<AFarmGreenhouse>(Placed))
	{
		House->LayOut(FVector2D(Size.X, Size.Y) * Cell, Cell);
	}
	else if (AWarehouse* Warehouse = Cast<AWarehouse>(Placed))
	{
		Warehouse->LayOut(FVector2D(Size.X, Size.Y) * Cell, Cell);
	}
	else if (AFarmRoad* Road = Cast<AFarmRoad>(Placed))
	{
		Road->LayOut(Size, Cell, RoadSurfaces.FindRef(ID));
	}
	else if (AStorageContainer* Barn = Cast<AStorageContainer>(Placed))
	{
		// Without its model, stretch the crate over most of the footprint, standing on the tiles.
		if (BarnMesh && Barn->Mesh && !Models.Contains(ID))
		{
			Barn->Mesh->SetStaticMesh(BarnMesh);
			const FVector MeshSize = BarnMesh->GetBounds().BoxExtent * 2.0f;
			const FVector Target(Size.X * Cell * 0.8f, Size.Y * Cell * 0.8f, Cell * 0.9f);
			const FVector Scale(Target.X / FMath::Max(MeshSize.X, 1.0f), Target.Y / FMath::Max(MeshSize.Y, 1.0f), Target.Z / FMath::Max(MeshSize.Z, 1.0f));
			Barn->SetActorScale3D(Scale);
			const float Bottom = (BarnMesh->GetBounds().Origin.Z - BarnMesh->GetBounds().BoxExtent.Z) * Scale.Z;
			Barn->SetActorLocation(Centre - FVector(0.0f, 0.0f, Bottom));
		}
	}

	// The finished model goes over whatever the building made of placeholder props.
	if (const FFarmBuildingModel* Model = Models.Find(ID))
	{
		const TArray<UStaticMeshComponent*> Parts = FarmBuildingModels::Dress(Placed, *Model, FVector2D(Size.X, Size.Y) * Cell);
		// The windmill's blades take over from the mill's plank sails, turning while it grinds.
		AMill* Mill = Cast<AMill>(Placed);
		if (Mill && Parts.Num() > 1 && Model->Parts[1])
		{
			const FTransform Fit = Parts[1]->GetRelativeTransform();
			const FVector Hub = Fit.TransformPosition(Model->Parts[1]->GetBoundingBox().GetCenter());
			Mill->UseBlades(Parts[1], Hub, Fit.TransformVectorNoScale(FVector::YAxisVector));
		}
	}

	for (int32 X = 0; X < Size.X; ++X)
	{
		for (int32 Y = 0; Y < Size.Y; ++Y)
		{
			Occupants.Add(Origin + FIntPoint(X, Y), Placed);
		}
	}
	Buildings.Add({ ID, Origin, Size, Placed });
	return Placed;
}

AActor* AGridPlacement::GetOccupant(FIntPoint Cell) const
{
	const TWeakObjectPtr<AActor>* Found = Occupants.Find(Cell);
	return Found ? Found->Get() : nullptr;
}

bool AGridPlacement::Remove(AActor* Placed)
{
	if (!Placed) return false;
	TArray<FIntPoint> Cells;
	for (const TPair<FIntPoint, TWeakObjectPtr<AActor>>& Pair : Occupants)
	{
		if (Pair.Value.Get() == Placed) Cells.Add(Pair.Key);
	}
	if (Cells.IsEmpty()) return false;
	for (const FIntPoint& Cell : Cells) Occupants.Remove(Cell);
	Buildings.RemoveAll([Placed](const FPlacedBuilding& Building) { return Building.Actor.Get() == Placed; });
	if (ATileGrid* Found = ResolveGrid()) Found->RemovePlot(Cells[0]);
	Placed->Destroy();
	return true;
}

const AGridPlacement::FPlacedBuilding* AGridPlacement::FindBuilding(FIntPoint Cell) const
{
	for (const FPlacedBuilding& Building : Buildings)
	{
		if (!Building.Actor.IsValid()) continue;
		const FIntPoint Local = Cell - Building.Origin;
		if (Local.X >= 0 && Local.Y >= 0 && Local.X < Building.Size.X && Local.Y < Building.Size.Y) return &Building;
	}
	return nullptr;
}

bool AGridPlacement::FindPlaced(FIntPoint Cell, FName& OutID, FIntPoint& OutOrigin, FIntPoint& OutSize) const
{
	if (const FPlacedBuilding* Building = FindBuilding(Cell))
	{
		OutID = Building->ID;
		OutOrigin = Building->Origin;
		OutSize = Building->Size;
		return true;
	}
	// Farmland is only a plot on the grid, with no actor.
	ATileGrid* Found = ResolveGrid();
	const FPlotData* Plot = Found ? Found->GetPlot(Cell) : nullptr;
	if (!Plot || Plot->Type != Field) return false;
	OutID = GridPlacement::Farmland;
	OutOrigin = Plot->Min;
	OutSize = Plot->Max - Plot->Min + FIntPoint(1, 1);
	return true;
}

bool AGridPlacement::CanRemoveAt(FIntPoint Cell, FText& OutReason) const
{
	FName ID;
	FIntPoint Origin, Size;
	if (!FindPlaced(Cell, ID, Origin, Size))
	{
		OutReason = LOCTEXT("NothingToRemove", "Nothing built here");
		return false;
	}

	// The rules (#32) never throw anything away: what a plot or building holds must go first.
	const FPlacedBuilding* Building = FindBuilding(Cell);
	if (Building && !Cast<AFarmGreenhouse>(Building->Actor.Get()))
	{
		const AActor* Actor = Building->Actor.Get();
		if (const AAnimalPen* Pen = Cast<AAnimalPen>(Actor); Pen && !Pen->GetAnimals().IsEmpty())
		{
			OutReason = LOCTEXT("PenHasAnimals", "Animals live here: move the pen instead");
			return false;
		}
		TArray<UStorageComponent*> Stores;
		Actor->GetComponents<UStorageComponent>(Stores);
		for (const UStorageComponent* Store : Stores)
		{
			if (!Store->GetItems().IsEmpty())
			{
				OutReason = LOCTEXT("StorageNotEmpty", "Take out what's stored inside first");
				return false;
			}
		}
	}
	else if (const ATileGrid* Found = ResolveGrid())
	{
		for (int32 X = 0; X < Size.X; ++X)
		{
			for (int32 Y = 0; Y < Size.Y; ++Y)
			{
				const FTileData* Tile = Found->GetTile(Origin + FIntPoint(X, Y));
				if (Tile && Tile->PlantType != NoPlant)
				{
					OutReason = LOCTEXT("PlotHasCrops", "Harvest the crops first, or move the plot instead");
					return false;
				}
			}
		}
	}
	OutReason = FText::GetEmpty();
	return true;
}

bool AGridPlacement::RemoveAt(FIntPoint Cell)
{
	FText Reason;
	if (!CanRemoveAt(Cell, Reason)) return false;
	if (const FPlacedBuilding* Building = FindBuilding(Cell)) return Remove(Building->Actor.Get());
	ATileGrid* Found = ResolveGrid();
	if (!Found) return false;
	Found->RemovePlot(Cell);
	return true;
}

bool AGridPlacement::CanMove(FIntPoint From, FIntPoint NewOrigin, FText& OutReason) const
{
	FName ID;
	FIntPoint Origin, Size;
	const ATileGrid* Found = ResolveGrid();
	if (!Found || !FindPlaced(From, ID, Origin, Size))
	{
		OutReason = LOCTEXT("NothingToMove", "Nothing built here");
		return false;
	}
	if (NewOrigin == Origin)
	{
		OutReason = LOCTEXT("SameSpot", "It's already here");
		return false;
	}
	for (int32 X = 0; X < Size.X; ++X)
	{
		for (int32 Y = 0; Y < Size.Y; ++Y)
		{
			const FIntPoint Cell = NewOrigin + FIntPoint(X, Y);
			const FTileData* Tile = Found->GetTile(Cell);
			if (!Tile)
			{
				OutReason = LOCTEXT("Outside", "Outside the farm");
				return false;
			}
			if (Tile->Type == OvergrownTile)
			{
				OutReason = LOCTEXT("Overgrown", "Tiles are overgrown: clear them with the hoe");
				return false;
			}
			// Its own tiles are free: it can shuffle over by one.
			const FIntPoint Local = Cell - Origin;
			const bool bOwn = Local.X >= 0 && Local.Y >= 0 && Local.X < Size.X && Local.Y < Size.Y;
			if (!bOwn && (Tile->Type != PlaceholderTile || GetOccupant(Cell)))
			{
				OutReason = LOCTEXT("Occupied", "Something is already here");
				return false;
			}
		}
	}
	if (IsTakenByLevel(NewOrigin, Size, OutReason)) return false;
	OutReason = FText::GetEmpty();
	return true;
}

bool AGridPlacement::Move(FIntPoint From, FIntPoint NewOrigin)
{
	FText Reason;
	FName ID;
	FIntPoint Origin, Size;
	ATileGrid* Found = ResolveGrid();
	if (!Found || !CanMove(From, NewOrigin, Reason) || !FindPlaced(From, ID, Origin, Size)) return false;
	const FPlacedBuilding* Record = FindBuilding(From);
	const int32 Index = Record ? static_cast<int32>(Record - Buildings.GetData()) : INDEX_NONE;

	// The grid carries the tiles, crops included.
	if (!Found->MovePlot(From, NewOrigin)) return false;
	if (Index == INDEX_NONE) return true;

	FPlacedBuilding& Building = Buildings[Index];
	AActor* Actor = Building.Actor.Get();
	const FVector Delta = FarmPlacement::FootprintCentre(*this, NewOrigin, Size) - FarmPlacement::FootprintCentre(*this, Origin, Size);
	Actor->SetActorLocation(Actor->GetActorLocation() + Delta);
	for (int32 X = 0; X < Size.X; ++X)
	{
		for (int32 Y = 0; Y < Size.Y; ++Y) Occupants.Remove(Origin + FIntPoint(X, Y));
	}
	for (int32 X = 0; X < Size.X; ++X)
	{
		for (int32 Y = 0; Y < Size.Y; ++Y) Occupants.Add(NewOrigin + FIntPoint(X, Y), Actor);
	}
	Building.Origin = NewOrigin;

	// The animals come along, each standing where it stood in the pen. The gate turns to face
	// the farm from the new spot.
	if (AAnimalPen* Pen = Cast<AAnimalPen>(Actor))
	{
		Pen->FaceGateTowardFarm();
		for (AFarmAnimal* Animal : Pen->GetAnimals())
		{
			Animal->SetActorLocation(Animal->GetActorLocation() + Delta);
			Animal->AssignPen(Pen);
		}
	}
	return true;
}

#undef LOCTEXT_NAMESPACE
