// Fill out your copyright notice in the Description page of Project Settings.


#include "Tilemap/TileGrid.h"
#include "Tilemap/TileWildernessComponent.h"
#include "Environment/FarmWeatherSubsystem.h"

#include "Components/FarmMilestonesComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Data/CropGrowthData.h"
#include "Engine/DataTable.h"
#include "Engine/StaticMesh.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"


namespace
{
	// Demo speed-up: crops grow this many times faster, while a watering still lasts its real
	// time, so one watering carries a crop to ripe. Type "Farm.DemoGrowth 10" in the console.
	TAutoConsoleVariable<float> CVarDemoGrowth(
		TEXT("Farm.DemoGrowth"), 1.0f,
		TEXT("Multiplies crop growth without using water faster (1 = normal). For demos."));
}

float ATileGrid::GetDemoGrowth()
{
	return FMath::Max(CVarDemoGrowth.GetValueOnGameThread(), 0.0f);
}

ATileGrid::ATileGrid()
{
	PrimaryActorTick.bCanEverTick = true;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);
	Wilderness = CreateDefaultSubobject<UTileWildernessComponent>(TEXT("Wilderness"));
	Wilderness->SetupAttachment(Root);

	static ConstructorHelpers::FObjectFinder<UDataTable> DefaultGrowth(TEXT("/Game/_Main/Data/DT_CropGrowth.DT_CropGrowth"));
	if (DefaultGrowth.Succeeded()) CropGrowthTable = DefaultGrowth.Object;
	static ConstructorHelpers::FObjectFinder<UStaticMesh> DefaultCrop(TEXT("/Engine/BasicShapes/Cone.Cone"));
	if (DefaultCrop.Succeeded()) CropPlaceholderMesh = DefaultCrop.Object;
	static ConstructorHelpers::FObjectFinder<UStaticMesh> DefaultBorder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (DefaultBorder.Succeeded()) PlotBorderMesh = DefaultBorder.Object;
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> DefaultBorderMaterial(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	if (DefaultBorderMaterial.Succeeded()) PlotBorderMaterial = DefaultBorderMaterial.Object;
}

void ATileGrid::RefreshPlotBorders()
{
	for (const TPair<uint8, TObjectPtr<UInstancedStaticMeshComponent>>& Pair : BorderMeshes)
	{
		if (Pair.Value) Pair.Value->ClearInstances();
	}
	if (!bShowPlotBorders || !PlotBorderMesh) return;

	const float Thickness = CellSize * PlotBorderWidth;
	const float Height = CellSize * PlotBorderHeight;
	// The engine cube is 100 units on a side, centred on its origin.
	const FVector MeshSize = PlotBorderMesh->GetBounds().BoxExtent * 2.0f;
	auto MeshScale = [&MeshSize](const FVector& Size)
	{
		return FVector(Size.X / FMath::Max(MeshSize.X, 1.0f), Size.Y / FMath::Max(MeshSize.Y, 1.0f), Size.Z / FMath::Max(MeshSize.Z, 1.0f));
	};

	for (const TSharedPtr<FPlotData>& Plot : Plots)
	{
		if (!Plot.IsValid() || Plot->Type == Pasture || Plot->bNoFoundation) continue;
		UInstancedStaticMeshComponent* Mesh = FindOrMakeBorderMesh(Plot->Type);
		if (!Mesh) continue;

		// Plot corners in the grid's own space; the edging sits just inside them, on the tiles.
		const FVector Low(Plot->Min.X * CellSize, Plot->Min.Y * CellSize, 0.0f);
		const FVector High((Plot->Max.X + 1) * CellSize, (Plot->Max.Y + 1) * CellSize, 0.0f);
		const float Surface = GetActorTransform().InverseTransformPosition(FVector(0.0f, 0.0f, GetSurfaceHeight(Plot->Min))).Z;
		const float Z = Surface + Height * 0.5f;
		const float LengthX = High.X - Low.X;
		const float LengthY = High.Y - Low.Y;
		const float MidX = (Low.X + High.X) * 0.5f;
		const float MidY = (Low.Y + High.Y) * 0.5f;
		const FTransform Edges[] = {
			FTransform(FRotator::ZeroRotator, FVector(MidX, Low.Y + Thickness * 0.5f, Z), MeshScale(FVector(LengthX, Thickness, Height))),
			FTransform(FRotator::ZeroRotator, FVector(MidX, High.Y - Thickness * 0.5f, Z), MeshScale(FVector(LengthX, Thickness, Height))),
			FTransform(FRotator::ZeroRotator, FVector(Low.X + Thickness * 0.5f, MidY, Z), MeshScale(FVector(Thickness, LengthY - Thickness * 2.0f, Height))),
			FTransform(FRotator::ZeroRotator, FVector(High.X - Thickness * 0.5f, MidY, Z), MeshScale(FVector(Thickness, LengthY - Thickness * 2.0f, Height))),
		};
		for (const FTransform& Edge : Edges) Mesh->AddInstance(Edge);
	}
}

UInstancedStaticMeshComponent* ATileGrid::FindOrMakeBorderMesh(const EPlotType Type)
{
	if (TObjectPtr<UInstancedStaticMeshComponent>* Found = BorderMeshes.Find(static_cast<uint8>(Type)))
	{
		return *Found;
	}
	UInstancedStaticMeshComponent* Mesh = NewObject<UInstancedStaticMeshComponent>(this);
	Mesh->SetStaticMesh(PlotBorderMesh);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mesh->SetCastShadow(false);
	Mesh->SetupAttachment(Root);
	if (PlotBorderMaterial)
	{
		UMaterialInstanceDynamic* Tinted = UMaterialInstanceDynamic::Create(PlotBorderMaterial, this);
		Tinted->SetVectorParameterValue(TEXT("Color"), Type == Field ? FieldBorderColor : FoundationBorderColor);
		Mesh->SetMaterial(0, Tinted);
	}
	if (GetWorld()) Mesh->RegisterComponent();
	BorderMeshes.Add(static_cast<uint8>(Type), Mesh);
	return Mesh;
}

int32 ATileGrid::GetPlotBorderCount(const EPlotType Type) const
{
	const TObjectPtr<UInstancedStaticMeshComponent>* Found = BorderMeshes.Find(static_cast<uint8>(Type));
	return Found && *Found ? (*Found)->GetInstanceCount() : 0;
}

void ATileGrid::RefreshAllTiles()
{
	for (const TPair<FIntPoint, TSharedPtr<FTileData>>& Pair : Tiles)
	{
		RefreshTileVisual(Pair.Key);
	}
}

void ATileGrid::Clear()
{
	Plots.Empty();
	RefreshPlotBorders();
	UpdateAccumulator = 0.0f;

	// Tiles inside the grid keep their meshes and only change what they show: making every one of
	// them again froze the game for seconds on each load.
	FIntPoint Min, Max;
	GetGridBounds(Min, Max);
	TArray<FIntPoint> Cells;
	Tiles.GetKeys(Cells);
	for (const FIntPoint& Cell : Cells)
	{
		if (Cell.X >= Min.X && Cell.X <= Max.X && Cell.Y >= Min.Y && Cell.Y <= Max.Y)
		{
			PlaceTile(Cell, StartsCleared(Cell) ? PlaceholderTile : OvergrownTile);
		}
		else
		{
			RemoveTile(Cell);
		}
	}
	InitializeGrid();
}

void ATileGrid::GetGridBounds(FIntPoint& OutMin, FIntPoint& OutMax) const
{
	// Width x Length cells, centred on the origin.
	OutMin = FIntPoint(-Width / 2, -Length / 2);
	OutMax = FIntPoint(OutMin.X + Width - 1, OutMin.Y + Length - 1);
}

UMaterialInterface* ATileGrid::GetMaterialForType(const ETileType Type) const
{
	switch (Type)
	{
	case PlaceholderTile: return PlaceholderTileMaterial;
	case OvergrownTile:   return OvergrownTileMaterial;
	case FieldTile:       return FieldTileMaterial;
	case FoundationTile:  return FoundationTileMaterial;
	case PastureTile:     return PastureTileMaterial;
	default:              return nullptr;
	}
}

void ATileGrid::BeginPlay()
{
	Super::BeginPlay();
	InitializeGrid();
}

void ATileGrid::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	UpdateAccumulator += DeltaTime;
	if (UpdateAccumulator >= UpdateInterval)
	{
		const float Step = UpdateAccumulator;
		UpdateAccumulator = 0.0f;
		UpdateTiles(Step);
	}
}

FTileGridSaveData ATileGrid::SaveTileGrid()
{
	FTileGridSaveData SaveData;

	for (const TSharedPtr<FPlotData>& Plot : Plots)
	{
		if (Plot.IsValid())
		{
			SaveData.Plots.Add(*Plot);
		}
	}

	for (const TPair<FIntPoint, TSharedPtr<FTileData>>& Tile : Tiles)
	{
		if (Tile.Value.IsValid())
		{
			if (Tile.Value->Type == OvergrownTile) { continue; }
			SaveData.Tiles.Add(Tile.Key, *Tile.Value);
		}
	}

	// Overgrown tiles are rebuilt on load, so record the starting cells that were removed.
	FIntPoint Min, Max;
	GetGridBounds(Min, Max);
	for (int32 X = Min.X; X <= Max.X; X++)
	{
		for (int32 Y = Min.Y; Y <= Max.Y; Y++)
		{
			const FIntPoint Cell(X, Y);
			if (!Tiles.Contains(Cell)) SaveData.RemovedTiles.Add(Cell);
		}
	}

	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(-1, 2.0f, FColor::Yellow, FString::Printf(TEXT("%d plots saved."), SaveData.Plots.Num()));
		GEngine->AddOnScreenDebugMessage(-1, 2.0f, FColor::Yellow, FString::Printf(TEXT("%d tiles saved."), SaveData.Tiles.Num()));
	}

	return SaveData;
}

void ATileGrid::LoadTileGrid(FTileGridSaveData TileGridSaveData)
{
	UE_LOG(LogTemp, Warning, TEXT("LoadTileGrid: %d tiles, %d plots in save."), TileGridSaveData.Tiles.Num(), TileGridSaveData.Plots.Num());

	for (const TPair<FIntPoint, FTileData>& Tile : TileGridSaveData.Tiles)
	{
		if (FTileData* NewTile = PlaceTile(Tile.Key, Tile.Value.Type))
		{
			*NewTile = Tile.Value;
			RefreshCropVisual(Tile.Key);
		}
	}

	for (const FPlotData& Plot : TileGridSaveData.Plots)
	{
		Plots.Add(MakeShared<FPlotData>(Plot));
		// The ground under a greenhouse was drawn before its plot came back.
		if (Plot.BuildingType == Greenhouse || Plot.bNoFoundation) RefreshPlotTiles(Plot);
	}

	for (const FIntPoint& Cell : TileGridSaveData.RemovedTiles)
	{
		RemoveTile(Cell);
	}
	RefreshPlotBorders();
}

void ATileGrid::InitializeGrid()
{
	FIntPoint Min, Max;
	GetGridBounds(Min, Max);
	for (int32 x = Min.X; x <= Max.X; x++)
	{
		for (int32 y = Min.Y; y <= Max.Y; y++)
		{
			FIntPoint Position(x, y);
			if (!GetTile(Position)) PlaceTile(Position, StartsCleared(Position) ? PlaceholderTile : OvergrownTile);
		}
	}
	if (bGrowWilderness && Wilderness && GetWorld() && GetWorld()->IsGameWorld())
	{
		// Plants stand on top of the overgrown tiles.
		const float Top = OvergrownTileMesh ? OvergrownTileMesh->GetBoundingBox().Max.Z : 0.0f;
		// Already grown over this same land: each tile has shown or hidden its own plants.
		if (Wilderness->IsPopulatedFor(Min, Max, CellSize, Top)) return;
		Wilderness->Populate(Min, Max, CellSize, Top, [this](FIntPoint Cell)
		{
			const FTileData* Tile = GetTile(Cell);
			return Tile && Tile->Type == OvergrownTile;
		});
	}
}

bool ATileGrid::StartsCleared(const FIntPoint Cell) const
{
	if (StartAreaMax.X < StartAreaMin.X || StartAreaMax.Y < StartAreaMin.Y) return false;
	const bool bInsideX = Cell.X >= StartAreaMin.X && Cell.X <= StartAreaMax.X;
	const bool bInsideY = Cell.Y >= StartAreaMin.Y && Cell.Y <= StartAreaMax.Y;
	if (bInsideX && bInsideY) return true;

	// One cell out, on a side (not a corner): cleared by a fixed coin toss for a ragged edge.
	const bool bNearX = Cell.X >= StartAreaMin.X - 1 && Cell.X <= StartAreaMax.X + 1;
	const bool bNearY = Cell.Y >= StartAreaMin.Y - 1 && Cell.Y <= StartAreaMax.Y + 1;
	if (!bNearX || !bNearY || (!bInsideX && !bInsideY)) return false;
	const uint32 Hash = HashCombine(GetTypeHash(Cell.X * 73856093), GetTypeHash(Cell.Y * 19349663));
	return (Hash % 1000) < static_cast<uint32>(StartAreaEdgeChance * 1000.0f);
}

FTileData* ATileGrid::GetTile(const FIntPoint Position) const
{
	const TSharedPtr<FTileData>* Found = Tiles.Find(Position);
	return Found ? Found->Get() : nullptr;
}

FTileData* ATileGrid::PlaceTile(const FIntPoint Position, const ETileType Type)
{
	// A plot owns its tiles; replacing one would leave the plot with a tile of the wrong type.
	if (GetPlot(Position))
	{
		return nullptr;
	}
	// A tile already there is replaced, but keeps its mesh component.
	const TSharedPtr<FTileData> Tile = MakeShared<FTileData>();
	Tile->Type = Type;
	Tiles.Add(Position, Tile);

	RefreshTileVisual(Position);
	return Tile.Get();
}

void ATileGrid::RemoveTile(const FIntPoint Position)
{
	if (!Tiles.Contains(Position))
	{
		return;
	}

	RemovePlot(Position);

	Tiles.Remove(Position);
	RefreshTileVisual(Position);
}

bool ATileGrid::PlotContains(const FPlotData& Plot, const FIntPoint Position)
{
	return Plot.Min.X <= Position.X && Position.X <= Plot.Max.X && Plot.Min.Y <= Position.Y && Position.Y <= Plot.Max.Y;
}

ETileType ATileGrid::TileTypeForPlot(const EPlotType Type)
{
	switch (Type)
	{
	case Field:    return FieldTile;
	case Pasture:  return PastureTile;
	case Building: return FoundationTile;
	}
	return PlaceholderTile;
}

FPlotData* ATileGrid::GetPlot(const FIntPoint Position)
{
	for (const TSharedPtr<FPlotData>& Plot : Plots)
	{
		if (PlotContains(*Plot, Position))
		{
			return Plot.Get();
		}
	}
	return nullptr;
}

FPlotData* ATileGrid::CreatePlot(const FIntPoint Position1, const FIntPoint Position2, const EPlotType Type)
{
	const FIntPoint Min(FMath::Min(Position1.X, Position2.X), FMath::Min(Position1.Y, Position2.Y));
	const FIntPoint Max(FMath::Max(Position1.X, Position2.X), FMath::Max(Position1.Y, Position2.Y));
	
	for (int32 X = Min.X; X <= Max.X; X++)
	{
		for (int32 Y = Min.Y; Y <= Max.Y; Y++)
		{
			const FTileData* Tile = GetTile(FIntPoint(X, Y));
			if (!Tile || Tile->Type != PlaceholderTile)
			{
				return nullptr;
			}
		}
	}

	const ETileType NewType = TileTypeForPlot(Type);
	for (int32 X = Min.X; X <= Max.X; X++)
	{
		for (int32 Y = Min.Y; Y <= Max.Y; Y++)
		{
			const FIntPoint Cell(X, Y);
			GetTile(Cell)->Type = NewType;
			RefreshTileVisual(Cell);
		}
	}

	const TSharedPtr<FPlotData> Plot = MakeShared<FPlotData>();
	Plot->Type = Type;
	Plot->Min = Min;
	Plot->Max = Max;
	Plots.Add(Plot);
	RefreshPlotBorders();

	return Plot.Get();
}

void ATileGrid::RemovePlot(const FIntPoint Position)
{
	for (int32 i = 0; i < Plots.Num(); i++)
	{
		if (PlotContains(*Plots[i], Position))
		{
			// Off the list first, so the tiles redraw as open ground (no longer under glass).
			const FPlotData Plot = *Plots[i];
			Plots.RemoveAt(i);
			for (int32 X = Plot.Min.X; X <= Plot.Max.X; X++)
			{
				for (int32 Y = Plot.Min.Y; Y <= Plot.Max.Y; Y++)
				{
					const FIntPoint Cell(X, Y);
					if (FTileData* Tile = GetTile(Cell))
					{
						*Tile = FTileData();
						RefreshTileVisual(Cell);
					}
				}
			}

			RefreshPlotBorders();
			return;
		}
	}
}

bool ATileGrid::MovePlot(const FIntPoint From, const FIntPoint NewMin)
{
	FPlotData* Plot = GetPlot(From);
	if (!Plot)
	{
		return false;
	}
	const FIntPoint OldMin = Plot->Min;
	const FIntPoint Extent = Plot->Max - Plot->Min;
	if (NewMin == OldMin)
	{
		return true;
	}

	// Every tile of the new spot must be free, except the ones the plot already covers.
	for (int32 X = 0; X <= Extent.X; X++)
	{
		for (int32 Y = 0; Y <= Extent.Y; Y++)
		{
			const FIntPoint Cell = NewMin + FIntPoint(X, Y);
			const FTileData* Tile = GetTile(Cell);
			if (!Tile)
			{
				return false;
			}
			if (!PlotContains(*Plot, Cell) && (Tile->Type != PlaceholderTile || GetPlot(Cell)))
			{
				return false;
			}
		}
	}

	// Lift the tiles off, then set them down at the new spot.
	TArray<FTileData> Lifted;
	Lifted.Reserve((Extent.X + 1) * (Extent.Y + 1));
	for (int32 X = 0; X <= Extent.X; X++)
	{
		for (int32 Y = 0; Y <= Extent.Y; Y++)
		{
			FTileData* Tile = GetTile(OldMin + FIntPoint(X, Y));
			Lifted.Add(*Tile);
			*Tile = FTileData();
		}
	}
	Plot->Min = NewMin;
	Plot->Max = NewMin + Extent;
	int32 Index = 0;
	for (int32 X = 0; X <= Extent.X; X++)
	{
		for (int32 Y = 0; Y <= Extent.Y; Y++)
		{
			*GetTile(NewMin + FIntPoint(X, Y)) = Lifted[Index++];
		}
	}

	for (int32 X = 0; X <= Extent.X; X++)
	{
		for (int32 Y = 0; Y <= Extent.Y; Y++)
		{
			for (const FIntPoint Cell : { OldMin + FIntPoint(X, Y), NewMin + FIntPoint(X, Y) })
			{
				RefreshTileVisual(Cell);
				RefreshCropVisual(Cell);
			}
		}
	}
	RefreshPlotBorders();
	return true;
}

EPlantType ATileGrid::PlantForSeed(const FName SeedItemID)
{
	// Each crop with seed and crop items in DT_Items.
	if (SeedItemID == FName(TEXT("WheatSeed"))) return Wheat;
	if (SeedItemID == FName(TEXT("CarrotSeed"))) return Carrots;
	if (SeedItemID == FName(TEXT("PotatoSeed"))) return Potatoes;
	return NoPlant;
}

FName ATileGrid::CropItemFor(const EPlantType Plant)
{
	switch (Plant)
	{
	case Wheat: return FName(TEXT("Wheat"));
	case Carrots: return FName(TEXT("Carrot"));
	case Potatoes: return FName(TEXT("Potato"));
	default:    return NAME_None;
	}
}

bool ATileGrid::SetBuilding(const FIntPoint Position, const EBuildingType NewBuilding)
{
	FPlotData* Plot = GetPlot(Position);
	if (!Plot || Plot->Type != Building)
	{
		return false;
	}
	Plot->BuildingType = NewBuilding;
	return true;
}

bool ATileGrid::PlantAt(const FIntPoint Position, const EPlantType Plant)
{
	FTileData* Tile = GetTile(Position);
	if (!Tile || Tile->Type != FieldTile || Tile->PlantType != NoPlant || Plant == NoPlant)
	{
		return false;
	}
	Tile->PlantType = Plant;
	Tile->Growth = 0.0f;
	Tile->bWatered = false;
	Tile->WaterRemaining = 0.0f;
	Tile->WaterReceived = 0.0f;
	RefreshCropVisual(Position);
	return true;
}

bool ATileGrid::WaterAt(const FIntPoint Position)
{
	FTileData* Tile = GetTile(Position);
	// A ripe crop has nothing left to grow, so it takes no water.
	if (!Tile || Tile->Type != FieldTile || Tile->PlantType == NoPlant || Tile->Growth >= 1.0f)
	{
		return false;
	}
	const FCropGrowthRow* Row = FindCropGrowth(Tile->PlantType);
	const float Seconds = Row ? FMath::Max(Row->WaterSeconds, 0.1f) : 60.0f;
	// Watering tops the crop up rather than stacking, so it cannot be soaked for days at once.
	Tile->WaterReceived += Seconds - Tile->WaterRemaining;
	Tile->WaterRemaining = Seconds;
	Tile->bWatered = true;
	return true;
}

EPlantType ATileGrid::HarvestAt(const FIntPoint Position)
{
	FTileData* Tile = GetTile(Position);
	if (!Tile || Tile->PlantType == NoPlant || Tile->Growth < 1.0f)
	{
		return NoPlant;
	}

	const EPlantType Harvested = Tile->PlantType;
	Tile->PlantType = NoPlant;
	Tile->Growth = 0.0f;
	Tile->bWatered = false;
	Tile->WaterRemaining = 0.0f;
	Tile->WaterReceived = 0.0f;
	RefreshCropVisual(Position);

	OnPlantHarvested.Broadcast(Position, Harvested);
	UFarmMilestonesComponent::Report(this, EFarmStat::CropsHarvested);
	return Harvested;
}

bool ATileGrid::ClearAt(const FIntPoint Position)
{
	FTileData* Tile = GetTile(Position);
	if (Tile && Tile->Type == OvergrownTile)
	{
		RemoveTile(Position);
		PlaceTile(Position, PlaceholderTile);
		return true;
	}
	return false;
}

const FCropGrowthRow* ATileGrid::FindCropGrowth(const EPlantType Plant) const
{
	if (!CropGrowthTable || Plant == NoPlant) return nullptr;
	const FName RowName(*StaticEnum<EPlantType>()->GetNameStringByValue(static_cast<int64>(Plant)));
	return CropGrowthTable->FindRow<FCropGrowthRow>(RowName, TEXT("ATileGrid::FindCropGrowth"), false);
}

int32 ATileGrid::GetCropStage(const FIntPoint Position) const
{
	const FTileData* Tile = GetTile(Position);
	if (!Tile || Tile->PlantType == NoPlant) return -1;
	if (const FCropGrowthRow* Row = FindCropGrowth(Tile->PlantType)) return Row->StageAt(Tile->Growth);
	return Tile->Growth >= 1.0f ? 1 : 0;
}

bool ATileGrid::IsCropRipe(const FIntPoint Position) const
{
	const FTileData* Tile = GetTile(Position);
	return Tile && Tile->PlantType != NoPlant && Tile->Growth >= 1.0f;
}

TArray<FIntPoint> ATileGrid::GetRipeCrops() const
{
	TArray<FIntPoint> Ripe;
	for (const TPair<FIntPoint, TSharedPtr<FTileData>>& Pair : Tiles)
	{
		const FTileData* Tile = Pair.Value.Get();
		if (Tile && Tile->PlantType != NoPlant && Tile->Growth >= 1.0f) Ripe.Add(Pair.Key);
	}
	return Ripe;
}

void ATileGrid::UpdateTiles(const float DeltaTime)
{
	if (DeltaTime <= 0.0f || GrowthSpeed <= 0.0f) return;
	// Rain waters every crop; the season sets how fast they grow (not at all in winter).
	const UFarmWeatherSubsystem* Weather = UFarmWeatherSubsystem::Get(this);
	const bool bRain = Weather && Weather->IsRaining();
	SeasonGrowth = Weather ? Weather->GetGrowthMultiplier() : 1.0f;
	for (const TPair<FIntPoint, TSharedPtr<FTileData>>& Pair : Tiles)
	{
		if (Pair.Value.IsValid() && Pair.Value->PlantType != NoPlant)
		{
			// The greenhouse roof keeps the rain off: its crops need watering all year.
			if (bRain && !IsUnderGlass(Pair.Key)) WaterAt(Pair.Key);
			UpdateTile(Pair.Key, *Pair.Value, DeltaTime);
		}
	}
}

bool ATileGrid::SetUnderGlass(const FIntPoint Position, const bool bGlass)
{
	FPlotData* Plot = GetPlot(Position);
	if (!Plot || Plot->Type != Field) return false;
	Plot->BuildingType = bGlass ? Greenhouse : NoBuilding;
	RefreshPlotTiles(*Plot);
	return true;
}

void ATileGrid::RefreshPlotTiles(const FPlotData& Plot)
{
	for (int32 X = Plot.Min.X; X <= Plot.Max.X; ++X)
	{
		for (int32 Y = Plot.Min.Y; Y <= Plot.Max.Y; ++Y) RefreshTileVisual(FIntPoint(X, Y));
	}
}

bool ATileGrid::IsUnderGlass(const FIntPoint Position) const
{
	for (const TSharedPtr<FPlotData>& Plot : Plots)
	{
		if (Plot.IsValid() && Plot->BuildingType == Greenhouse && PlotContains(*Plot, Position)) return true;
	}
	return false;
}

float ATileGrid::GetCropGrowthSpeed(const FIntPoint Position) const
{
	if (IsUnderGlass(Position)) return FMath::Max(SeasonGrowth, 1.0f);
	if (SeasonGrowth > 0.0f) return SeasonGrowth;
	// Winter outdoors: only hardy crops grow, and slowly.
	const FTileData* Tile = GetTile(Position);
	const FCropGrowthRow* Row = Tile ? FindCropGrowth(Tile->PlantType) : nullptr;
	return Row ? FMath::Clamp(Row->WinterGrowth, 0.0f, 1.0f) : 0.0f;
}

void ATileGrid::UpdateTile(const FIntPoint Position, FTileData& Tile, const float DeltaTime)
{
	if (Tile.Growth >= 1.0f) return;
	const FCropGrowthRow* Row = FindCropGrowth(Tile.PlantType);
	const float Total = Row ? Row->TotalSeconds() : 0.0f;
	// A crop with no growth data, or one that has dried out, just waits. Nothing dies.
	if (!Row || Total <= 0.0f || Tile.WaterRemaining <= 0.0f)
	{
		Tile.bWatered = false;
		return;
	}

	// A crop that can't grow now (winter, outdoors, not hardy) lies dormant, keeping its water.
	const float Speed = GetCropGrowthSpeed(Position);
	if (Speed <= 0.0f) return;
	const int32 StageBefore = Row->StageAt(Tile.Growth);
	const float Watered = FMath::Min(DeltaTime * GrowthSpeed, Tile.WaterRemaining);
	const float Grown = Watered * GetDemoGrowth() * Speed;
	Tile.WaterRemaining = FMath::Max(Tile.WaterRemaining - Watered, 0.0f);
	Tile.bWatered = Tile.WaterRemaining > 0.0f;
	Tile.Growth = FMath::Min(Tile.Growth + Grown / Total, 1.0f);
	// Snap to ripe so float error cannot leave a crop a hair short of harvestable.
	if (Tile.Growth > 1.0f - KINDA_SMALL_NUMBER) Tile.Growth = 1.0f;

	const int32 StageAfter = Row->StageAt(Tile.Growth);
	if (StageAfter != StageBefore)
	{
		RefreshCropVisual(Position);
		OnCropStageChanged.Broadcast(Position, Tile.PlantType, StageAfter);
	}
}

FIntPoint ATileGrid::WorldPositionToGrid(const FVector Position) const
{
	const FVector L = GetActorTransform().InverseTransformPosition(Position) / CellSize;
	return FIntPoint(FMath::FloorToInt(L.X), FMath::FloorToInt(L.Y));
}

FVector ATileGrid::GridToWorldPosition(const FIntPoint Position) const
{
	const FVector Local((Position.X + 0.5f) * CellSize, (Position.Y + 0.5f) * CellSize, 0.0f);
	return GetActorTransform().TransformPosition(Local);
}

bool ATileGrid::PlaceTileAtWorld(const FVector WorldPosition, const ETileType Type)
{
	return PlaceTile(WorldPositionToGrid(WorldPosition), Type) != nullptr;
}

bool ATileGrid::RemoveTileAtWorld(const FVector WorldPosition)
{
	const FIntPoint Cell = WorldPositionToGrid(WorldPosition);
	if (!Tiles.Contains(Cell))
	{
		return false;
	}
	RemoveTile(Cell);
	return true;
}

bool ATileGrid::CreatePlotFromWorld(const FVector WorldPosition1, const FVector WorldPosition2, const EPlotType Type)
{
	return CreatePlot(WorldPositionToGrid(WorldPosition1), WorldPositionToGrid(WorldPosition2), Type) != nullptr;
}

// ---------------------------------------------------------------------------
// Visuals
// ---------------------------------------------------------------------------

UStaticMesh* ATileGrid::GetMeshForType(const ETileType Type) const
{
	switch (Type)
	{
	case PlaceholderTile: return PlaceholderTileMesh;
	case OvergrownTile:   return OvergrownTileMesh;
	case FieldTile:       return FieldTileMesh;
	case FoundationTile:  return FoundationTileMesh;
	case PastureTile:     return PastureTileMesh;
	}
	return nullptr;
}

void ATileGrid::RefreshTileVisual(const FIntPoint Position)
{
	TObjectPtr<UStaticMeshComponent>* Existing = TileMeshes.Find(Position);
	const TSharedPtr<FTileData>* Tile = Tiles.Find(Position);
	// Clearing a tile clears what grew on it.
	if (Wilderness) Wilderness->SetCellWild(Position, Tile && (*Tile)->Type == OvergrownTile);

	// No tile -> no visual.
	if (!Tile)
	{
		if (Existing)
		{
			(*Existing)->DestroyComponent();
			TileMeshes.Remove(Position);
		}
		RefreshCropVisual(Position);
		return;
	}

	UStaticMeshComponent* Comp = Existing ? Existing->Get() : nullptr;
	if (!Comp)
	{
		Comp = NewObject<UStaticMeshComponent>(this);
		Comp->SetupAttachment(Root);
		Comp->RegisterComponent();
		Comp->SetRelativeLocation(FVector((Position.X + 0.5f) * CellSize, (Position.Y + 0.5f) * CellSize, 0.0f));
		Comp->SetRelativeScale3D(FVector(CellSize / 100.0f, CellSize / 100.0f, 1.0f));
		TileMeshes.Add(Position, Comp);
	}

	// Roads, decorations and modelled buildings stand on plain earth, not a foundation pad.
	const FPlotData* Over = (*Tile)->Type == FoundationTile ? GetPlot(Position) : nullptr;
	const ETileType Shown = Over && Over->bNoFoundation ? PlaceholderTile : (*Tile)->Type.GetValue();
	Comp->SetStaticMesh(GetMeshForType(Shown));
	if (TileMeshes.FindRef(Position))
	{
		Comp->SetStaticMesh(GetMeshForType(Shown));

		// Only override if one was assigned; otherwise the mesh's own material is kept
		if (UMaterialInterface* Mat = GetMaterialForType(Shown))
		{
			// Under glass: no snow settles and no rain soaks in.
			if (IsUnderGlass(Position))
			{
				UMaterialInstanceDynamic* Sheltered = UMaterialInstanceDynamic::Create(Mat, Comp);
				Sheltered->SetScalarParameterValue(TEXT("Sheltered"), 1.0f);
				Comp->SetMaterial(0, Sheltered);
			}
			else
			{
				Comp->SetMaterial(0, Mat);
			}
		}
		else
		{
			Comp->EmptyOverrideMaterials();
		}
	}

	RefreshCropVisual(Position);
}

void ATileGrid::RefreshCropVisual(const FIntPoint Position)
{
	const FTileData* Tile = GetTile(Position);
	TObjectPtr<UStaticMeshComponent>* Existing = CropMeshes.Find(Position);

	if (!Tile || Tile->PlantType == NoPlant)
	{
		if (Existing)
		{
			if (*Existing) (*Existing)->DestroyComponent();
			CropMeshes.Remove(Position);
		}
		return;
	}

	const FCropGrowthRow* Row = FindCropGrowth(Tile->PlantType);
	const int32 Stage = GetCropStage(Position);
	const int32 StageCount = Row ? Row->StageSeconds.Num() : 1;

	// The table's mesh for this stage if it has one, else the placeholder grown to size.
	UStaticMesh* Mesh = nullptr;
	bool bPlaceholder = false;
	if (Row && Row->StageMeshes.IsValidIndex(Stage) && !Row->StageMeshes[Stage].IsNull())
	{
		Mesh = Row->StageMeshes[Stage].LoadSynchronous();
	}
	if (!Mesh)
	{
		Mesh = CropPlaceholderMesh;
		bPlaceholder = true;
	}

	UStaticMeshComponent* Comp = Existing ? Existing->Get() : nullptr;
	if (!Comp)
	{
		Comp = NewObject<UStaticMeshComponent>(this);
		Comp->SetupAttachment(Root);
		Comp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Comp->SetGenerateOverlapEvents(false);
		Comp->RegisterComponent();
		CropMeshes.Add(Position, Comp);
	}
	Comp->SetStaticMesh(Mesh);

	// Sit on top of the tile's mesh, or on the grid plane when the tile has none.
	float GroundZ = 0.0f;
	if (const TObjectPtr<UStaticMeshComponent>* TileComp = TileMeshes.Find(Position))
	{
		if (*TileComp && (*TileComp)->GetStaticMesh())
		{
			GroundZ = GetActorTransform().InverseTransformPosition((*TileComp)->Bounds.GetBox().Max).Z;
		}
	}

	FVector Scale(CellSize / 100.0f);
	if (bPlaceholder)
	{
		// From a quarter of the cell at planting to most of it when ripe.
		const float Fraction = static_cast<float>(FMath::Max(Stage, 0) + 1) / static_cast<float>(StageCount + 1);
		Scale = FVector(0.5f * Fraction, 0.5f * Fraction, 0.8f * Fraction) * (CellSize / 100.0f);
	}
	Comp->SetRelativeScale3D(Scale);
	// Basic shapes are 100 units tall around their middle; lift them so the base sits on the ground.
	const float Lift = bPlaceholder ? 50.0f * Scale.Z : 0.0f;
	Comp->SetRelativeLocation(FVector((Position.X + 0.5f) * CellSize, (Position.Y + 0.5f) * CellSize, GroundZ + Lift));
}
float ATileGrid::GetSurfaceHeight(const FIntPoint Position) const
{
	// The top of the tile's mesh, or the grid plane where there is no tile.
	if (const TObjectPtr<UStaticMeshComponent>* TileComp = TileMeshes.Find(Position))
	{
		if (*TileComp && (*TileComp)->GetStaticMesh()) return (*TileComp)->Bounds.GetBox().Max.Z;
	}
	return GetActorLocation().Z;
}

bool ATileGrid::SetNoFoundation(const FIntPoint Position, const bool bNoFoundation)
{
	FPlotData* Plot = GetPlot(Position);
	if (!Plot) return false;
	Plot->bNoFoundation = bNoFoundation;
	RefreshPlotTiles(*Plot);
	RefreshPlotBorders();
	return true;
}
