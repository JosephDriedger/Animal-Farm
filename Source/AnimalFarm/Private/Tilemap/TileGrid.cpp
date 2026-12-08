// Fill out your copyright notice in the Description page of Project Settings.


#include "Tilemap/TileGrid.h"

#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"


ATileGrid::ATileGrid()
{
	PrimaryActorTick.bCanEverTick = true;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);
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
	// Tiles outside the starting area would otherwise keep their meshes after the data is gone.
	for (const TPair<FIntPoint, TObjectPtr<UStaticMeshComponent>>& Pair : TileMeshes)
	{
		if (Pair.Value) Pair.Value->DestroyComponent();
	}
	TileMeshes.Empty();
	Plots.Empty();
	Tiles.Empty();
	UpdateAccumulator = 0.0f;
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
		}
	}

	for (const FPlotData& Plot : TileGridSaveData.Plots)
	{
		Plots.Add(MakeShared<FPlotData>(Plot));
	}

	for (const FIntPoint& Cell : TileGridSaveData.RemovedTiles)
	{
		RemoveTile(Cell);
	}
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
			if (!GetTile(Position)) PlaceTile(Position, OvergrownTile);
		}
	}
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
	if (Tiles.Contains(Position))
	{
		RemoveTile(Position);
	}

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

	return Plot.Get();
}

void ATileGrid::RemovePlot(const FIntPoint Position)
{
	for (int32 i = 0; i < Plots.Num(); i++)
	{
		if (PlotContains(*Plots[i], Position))
		{
			const FPlotData& Plot = *Plots[i];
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

			Plots.RemoveAt(i);
			return;
		}
	}
}

EPlantType ATileGrid::PlantForSeed(const FName SeedItemID)
{
	// Only wheat has seed and crop items in DT_Items so far.
	if (SeedItemID == FName(TEXT("WheatSeed"))) return Wheat;
	return NoPlant;
}

FName ATileGrid::CropItemFor(const EPlantType Plant)
{
	switch (Plant)
	{
	case Wheat: return FName(TEXT("Wheat"));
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
	return true;
}

bool ATileGrid::WaterAt(const FIntPoint Position)
{
	FTileData* Tile = GetTile(Position);
	if (!Tile || Tile->Type != FieldTile || Tile->PlantType == NoPlant)
	{
		return false;
	}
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

	OnPlantHarvested.Broadcast(Position, Harvested);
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

void ATileGrid::UpdateTiles(const float DeltaTime)
{
	// TODO
}

void ATileGrid::UpdateTile(const FIntPoint Position, FTileData& Tile, const float DeltaTime)
{
	//TODO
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

	// No tile -> no visual.
	if (!Tile)
	{
		if (Existing)
		{
			(*Existing)->DestroyComponent();
			TileMeshes.Remove(Position);
		}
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

	Comp->SetStaticMesh(GetMeshForType((*Tile)->Type));
	if (TileMeshes.FindRef(Position))
	{
		Comp->SetStaticMesh(GetMeshForType((*Tile)->Type));

		// Only override if one was assigned; otherwise the mesh's own material is kept
		if (UMaterialInterface* Mat = GetMaterialForType((*Tile)->Type))
		{
			Comp->SetMaterial(0, Mat);
		}
	}
}