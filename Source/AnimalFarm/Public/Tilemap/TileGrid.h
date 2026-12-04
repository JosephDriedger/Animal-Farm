// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TileGrid.generated.h"

UENUM(BlueprintType)
enum ETileType : uint8 { PlaceholderTile, OvergrownTile, FieldTile, FoundationTile, PastureTile };

UENUM(BlueprintType)
enum EPlantType : uint8 { NoPlant, Wheat, Carrots, Potatoes };

UENUM(BlueprintType)
enum EPlotType : uint8 { Field, Pasture, Building };

UENUM(BlueprintType)
enum EBuildingType : uint8 { NoBuilding, Sprinkler, Farmhand };

// Plain C++ data (not UObjects), stored behind TSharedPtr so pointers handed out stay valid
// even when the containers resize.
struct FTileData
{
	ETileType Type = PlaceholderTile;
	EPlantType PlantType = NoPlant;
	float Growth = 0.0f;
	bool bWatered = false;
};

struct FPlotData
{
	EPlotType Type = Field;
	TTuple<FIntPoint, FIntPoint> Area;
	EBuildingType BuildingType = NoBuilding;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnPlantHarvested, FIntPoint, GridPosition, EPlantType, Plant);

UCLASS()
class ANIMALFARM_API ATileGrid : public AActor
{
	GENERATED_BODY()

public:
	ATileGrid();

	// --- Meshes (one per tile type) ---
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Grid")
	TObjectPtr<UStaticMesh> PlaceholderTileMesh;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Grid")
	TObjectPtr<UStaticMesh> OvergrownTileMesh;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Grid")
	TObjectPtr<UStaticMesh> FieldTileMesh;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Grid")
	TObjectPtr<UStaticMesh> FoundationTileMesh;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Grid")
	TObjectPtr<UStaticMesh> PastureTileMesh;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Grid")
	float CellSize = 100.0f;

	// --- Update tuning ---
	/** Seconds between tile updates. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Update")
	float UpdateInterval = 1.0f;

	UPROPERTY(BlueprintAssignable, Category="Update")
	FOnPlantHarvested OnPlantHarvested;

	/** Fired when a plant matures so Blueprint can swap its visual. */
	UFUNCTION(BlueprintImplementableEvent, Category="Update")
	void OnPlantMatured(FIntPoint GridPosition);

	// --- Blueprint / input friendly wrappers (world space) ---
	/** Places a tile in the grid cell under WorldPosition. Fails if the cell is occupied. */
	UFUNCTION(BlueprintCallable, Category="Grid")
	bool PlaceTileAtWorld(FVector WorldPosition, ETileType Type = PlaceholderTile);

	/** Removes the tile (and its whole plot, if any) under WorldPosition. */
	UFUNCTION(BlueprintCallable, Category="Grid")
	bool RemoveTileAtWorld(FVector WorldPosition);

	/** Merges the rectangle spanned by two world positions into a plot. All tiles must be placeholders. */
	UFUNCTION(BlueprintCallable, Category="Grid")
	bool CreatePlotFromWorld(FVector WorldPosition1, FVector WorldPosition2, EPlotType Type);

	UFUNCTION(BlueprintCallable, Category="Grid")
	bool PlantAt(FIntPoint Position, EPlantType Plant);

	UFUNCTION(BlueprintCallable, Category="Grid")
	bool WaterAt(FIntPoint Position);

	UFUNCTION(BlueprintCallable, Category="Grid")
	EPlantType HarvestAt(FIntPoint Position);

	/** Turns a Building plot into a Sprinkler / Farmhand. */
	UFUNCTION(BlueprintCallable, Category="Grid")
	bool SetBuilding(FIntPoint Position, EBuildingType NewBuilding);

	UFUNCTION(BlueprintCallable, BlueprintPure, Category="Grid")
	FIntPoint WorldPositionToGrid(const FVector Position) const;

	UFUNCTION(BlueprintCallable, BlueprintPure, Category="Grid")
	FVector GridToWorldPosition(const FIntPoint Position) const;

	// --- Core API (matches the UML) ---
	FTileData* GetTile(const FIntPoint Position);
	FTileData* PlaceTile(const FIntPoint Position, const ETileType Type);
	void RemoveTile(const FIntPoint Position);

	FPlotData* GetPlot(const FIntPoint Position);
	FPlotData* CreatePlot(const FIntPoint Position1, const FIntPoint Position2, const EPlotType Type);
	void RemovePlot(const FIntPoint Position);

	/** Runs one update step over every tile and building. Called automatically from Tick. */
	void UpdateTiles(float DeltaTime);

	virtual void Tick(float DeltaTime) override;

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, Category="Grid")
	TObjectPtr<USceneComponent> Root;

	// One layer: a single tile per cell.
	TMap<FIntPoint, TSharedPtr<FTileData>> Tiles;
	TArray<TSharedPtr<FPlotData>> Plots;

	// Visual for each tile, kept in sync by RefreshTileVisual.
	UPROPERTY()
	TMap<FIntPoint, TObjectPtr<UStaticMeshComponent>> TileMeshes;

private:
	float UpdateAccumulator = 0.0f;

	static bool PlotContains(const FPlotData& Plot, const FIntPoint Position);
	static ETileType TileTypeForPlot(const EPlotType Type);
	UStaticMesh* GetMeshForType(const ETileType Type) const;
	void RefreshTileVisual(const FIntPoint Position);

	void UpdateTile(const FIntPoint Position, FTileData& Tile, float DeltaTime);
	void WaterAround(const FPlotData& Plot, int32 Radius);
	void HarvestAround(const FPlotData& Plot, int32 Radius);
};