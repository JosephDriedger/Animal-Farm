// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interactable/FarmToolTarget.h"
#include "TileGrid.generated.h"

UENUM(BlueprintType)
enum ETileType : uint8 { PlaceholderTile, OvergrownTile, FieldTile, FoundationTile, PastureTile };

UENUM(BlueprintType)
enum EPlantType : uint8 { NoPlant, Wheat, Carrots, Potatoes };

UENUM(BlueprintType)
enum EPlotType : uint8 { Field, Pasture, Building };

UENUM(BlueprintType)
enum EBuildingType : uint8 { NoBuilding, Sprinkler, Farmhand, Greenhouse };

USTRUCT(BlueprintType)
struct FTileData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TEnumAsByte<ETileType> Type = PlaceholderTile;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TEnumAsByte<EPlantType> PlantType = NoPlant;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float Growth = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bWatered = false;

	// Seconds of water left from the last watering. Growth only advances while this lasts.
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float WaterRemaining = 0.0f;

	// Total seconds of water this crop has been given since it was planted.
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float WaterReceived = 0.0f;
};

USTRUCT(BlueprintType)
struct FPlotData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TEnumAsByte<EPlotType> Type = Field;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FIntPoint Min = FIntPoint::ZeroValue;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FIntPoint Max = FIntPoint::ZeroValue;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TEnumAsByte<EBuildingType> BuildingType = NoBuilding;

	// A road, a decoration or a building with its own model stands here: the ground stays
	// plain earth, with no foundation pad or edging.
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bNoFoundation = false;
};

USTRUCT(BlueprintType)
struct FTileGridSaveData
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite)
	TArray<FPlotData> Plots;

	UPROPERTY(BlueprintReadWrite)
	TMap<FIntPoint, FTileData> Tiles;

	// Cells of the starting grid that had no tile when saved. Older saves load this as empty.
	UPROPERTY(BlueprintReadWrite)
	TArray<FIntPoint> RemovedTiles;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnPlantHarvested, FIntPoint, GridPosition, EPlantType, Plant);
// Stage counts finished growth stages; it equals the row's stage count when the crop is ripe.
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnCropStageChanged, FIntPoint, GridPosition, EPlantType, Plant, int32, Stage);

struct FCropGrowthRow;
class UDataTable;

UCLASS()
class ANIMALFARM_API ATileGrid : public AActor, public IFarmToolTarget
{
	GENERATED_BODY()

public:
	ATileGrid();
	
	const int MaxHeight = 1;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Grid")
	int Width = 100;

	// Grass, weeds, rocks and trees on overgrown tiles, and a tree line around the grid.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Wilderness")
	TObjectPtr<class UTileWildernessComponent> Wilderness;

	// Grow the wilderness when play starts. Off by default so small grids (tests) stay light;
	// the main level's grid turns it on.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Wilderness")
	bool bGrowWilderness = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Grid")
	int Length = 100;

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

	// The starting clearing (#34): cells from StartAreaMin to StartAreaMax (inclusive) start
	// cleared and everything else overgrown. The default fits Lvl_Main's player start, shop
	// stall and starter pen. Set Max below Min for no clearing at all.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Grid|Start")
	FIntPoint StartAreaMin = FIntPoint(-3, -3);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Grid|Start")
	FIntPoint StartAreaMax = FIntPoint(2, 3);

	// Chance that a cell just outside the clearing starts cleared too, so its edge looks ragged
	// rather than square. The same cells every time.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Grid|Start", meta=(ClampMin="0", ClampMax="1"))
	float StartAreaEdgeChance = 0.35f;

	// Whether Cell starts cleared on a new farm.
	UFUNCTION(BlueprintPure, Category="Grid|Start")
	bool StartsCleared(FIntPoint Cell) const;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Update")
	float UpdateInterval = 1.0f;

	UPROPERTY(BlueprintAssignable, Category="Update")
	FOnPlantHarvested OnPlantHarvested;

	UPROPERTY(BlueprintAssignable, Category="Growth")
	FOnCropStageChanged OnCropStageChanged;

	// Growth rules per crop (FCropGrowthRow), one row per EPlantType name. Defaults to DT_CropGrowth.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Growth")
	TObjectPtr<UDataTable> CropGrowthTable;

	// Game seconds per real second for growth and water use. The day/night cycle (#37) can drive this.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Growth", meta=(ClampMin="0"))
	float GrowthSpeed = 1.0f;

	// The Farm.DemoGrowth console multiplier: growth only, water lasts as long as ever.
	static float GetDemoGrowth();

	// The season's growth speed (see UFarmWeatherSubsystem), read at each update: 1 in spring,
	// faster in summer, slower in autumn, 0 in winter. 1 when there is no weather.
	float GetSeasonGrowth() const { return SeasonGrowth; }

	// Whether Position is in a plot under a greenhouse: its crops grow all year and the rain
	// doesn't reach them.
	UFUNCTION(BlueprintPure, Category="Growth")
	bool IsUnderGlass(FIntPoint Position) const;

	// Puts the farmland plot at Position under glass, or takes it out, and redraws its ground.
	// False when there is no farmland plot there. The greenhouse building calls it.
	UFUNCTION(BlueprintCallable, Category="Growth")
	bool SetUnderGlass(FIntPoint Position, bool bGlass);

	// Shows plain earth instead of the foundation pad and edging under the plot at Position.
	// False when there is no plot there. Placement calls it for roads, decorations and modelled buildings.
	UFUNCTION(BlueprintCallable, Category="Plots")
	bool SetNoFoundation(FIntPoint Position, bool bNoFoundation);

	// How fast the crop at Position grows now, next to spring outdoors: the season's speed,
	// its own WinterGrowth outdoors in winter, and at least spring's under glass.
	UFUNCTION(BlueprintPure, Category="Growth")
	float GetCropGrowthSpeed(FIntPoint Position) const;

	// Shown for a stage with no mesh in the growth table, scaled up as the crop grows.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Growth")
	TObjectPtr<UStaticMesh> CropPlaceholderMesh;

	// The growth row for a plant, or null if the table has none.
	const FCropGrowthRow* FindCropGrowth(EPlantType Plant) const;

	// Finished growth stages of the crop at Position, or -1 when nothing is planted there.
	UFUNCTION(BlueprintCallable, BlueprintPure, Category="Growth")
	int32 GetCropStage(FIntPoint Position) const;

	UFUNCTION(BlueprintCallable, BlueprintPure, Category="Growth")
	bool IsCropRipe(FIntPoint Position) const;

	// Every cell with a ripe crop. Farmhands pick their work from these.
	TArray<FIntPoint> GetRipeCrops() const;
	
	UFUNCTION(BlueprintCallable, Category="Grid")
	bool PlaceTileAtWorld(FVector WorldPosition, ETileType Type = PlaceholderTile);

	UFUNCTION(BlueprintCallable, Category="Grid")
	bool RemoveTileAtWorld(FVector WorldPosition);

	UFUNCTION(BlueprintCallable, Category="Grid")
	bool CreatePlotFromWorld(FVector WorldPosition1, FVector WorldPosition2, EPlotType Type);

	UFUNCTION(BlueprintCallable, Category="Grid|Interaction")
	bool PlantAt(FIntPoint Position, EPlantType Plant);

	UFUNCTION(BlueprintCallable, Category="Grid|Interaction")
	bool WaterAt(FIntPoint Position);
	
	UFUNCTION(BlueprintCallable, Category="Grid|Interaction")
	bool ClearAt(const FIntPoint Position);

	UFUNCTION(BlueprintCallable, Category="Grid")
	EPlantType HarvestAt(FIntPoint Position);

	// The plant a seed item grows, by item ID. NoPlant for anything that is not a known seed.
	static EPlantType PlantForSeed(FName SeedItemID);

	// The item ID a ripe plant is harvested as. NAME_None when there is no item for it yet.
	static FName CropItemFor(EPlantType Plant);

	UFUNCTION(BlueprintCallable, Category="Grid")
	bool SetBuilding(FIntPoint Position, EBuildingType NewBuilding);

	UFUNCTION(BlueprintCallable, BlueprintPure, Category="Grid")
	FIntPoint WorldPositionToGrid(const FVector Position) const;

	UFUNCTION(BlueprintCallable, BlueprintPure, Category="Grid")
	FVector GridToWorldPosition(const FIntPoint Position) const;

	// World height of the top of the tile at Position, or of the grid plane where there is none.
	// Markers and crops sit on this.
	UFUNCTION(BlueprintCallable, BlueprintPure, Category="Grid")
	float GetSurfaceHeight(FIntPoint Position) const;

	FTileData* GetTile(const FIntPoint Position) const;
	FTileData* PlaceTile(const FIntPoint Position, const ETileType Type);
	void RemoveTile(const FIntPoint Position);

	FPlotData* GetPlot(const FIntPoint Position);
	FPlotData* CreatePlot(const FIntPoint Position1, const FIntPoint Position2, const EPlotType Type);
	void RemovePlot(const FIntPoint Position);
	// Moves the plot covering From so its lowest corner is at NewMin, taking its tiles (crops,
	// growth and water included) along. The new spot may overlap the old one; every other tile
	// it covers must exist and be free. False when there is no plot or it doesn't fit.
	bool MovePlot(const FIntPoint From, const FIntPoint NewMin);

	void UpdateTiles(float DeltaTime);

	virtual void Tick(float DeltaTime) override;
	
	FTileGridSaveData SaveTileGrid();
	
	void LoadTileGrid(FTileGridSaveData TileGridSaveData);
	
	void InitializeGrid();
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Grid|Materials")
	TObjectPtr<UMaterialInterface> PlaceholderTileMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Grid|Materials")
	TObjectPtr<UMaterialInterface> OvergrownTileMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Grid|Materials")
	TObjectPtr<UMaterialInterface> FieldTileMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Grid|Materials")
	TObjectPtr<UMaterialInterface> FoundationTileMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Grid|Materials")
	TObjectPtr<UMaterialInterface> PastureTileMaterial;

	// --- Plot borders (#8): a thin edging inside every field and building foundation, so
	// plots side by side read as separate. Pens have fences instead.

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Grid|Borders")
	bool bShowPlotBorders = true;

	// Stretched along each edge. Defaults to the engine cube.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Grid|Borders")
	TObjectPtr<UStaticMesh> PlotBorderMesh;

	// Tinted per plot type through its "Color" parameter. Defaults to BasicShapeMaterial.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Grid|Borders")
	TObjectPtr<UMaterialInterface> PlotBorderMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Grid|Borders")
	FLinearColor FieldBorderColor = FLinearColor(0.24f, 0.14f, 0.07f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Grid|Borders")
	FLinearColor FoundationBorderColor = FLinearColor(0.42f, 0.4f, 0.37f);

	// Width and height of the edging, as a share of a tile's size.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Grid|Borders", meta=(ClampMin="0.01", ClampMax="0.5"))
	float PlotBorderWidth = 0.06f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Grid|Borders", meta=(ClampMin="0.01", ClampMax="0.5"))
	float PlotBorderHeight = 0.04f;

	// Rebuilds every border from the plots. Placing, removing, moving and loading plots do this.
	UFUNCTION(BlueprintCallable, Category="Grid|Borders")
	void RefreshPlotBorders();

	// How many edge pieces are drawn for plots of Type, for tests.
	int32 GetPlotBorderCount(EPlotType Type) const;

	// Re-applies meshes/materials to every tile (call after changing properties at runtime)
	UFUNCTION(BlueprintCallable, Category="Grid")
	void RefreshAllTiles();
	
	void Clear();

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, Category="Grid")
	TObjectPtr<USceneComponent> Root;

	TMap<FIntPoint, TSharedPtr<FTileData>> Tiles;
	TArray<TSharedPtr<FPlotData>> Plots;

	UPROPERTY()
	TMap<FIntPoint, TObjectPtr<UStaticMeshComponent>> TileMeshes;

	UPROPERTY()
	TMap<FIntPoint, TObjectPtr<UStaticMeshComponent>> CropMeshes;

	// One instanced mesh per bordered plot type, made the first time a border is drawn.
	UPROPERTY(Transient)
	TMap<uint8, TObjectPtr<class UInstancedStaticMeshComponent>> BorderMeshes;

private:
	float UpdateAccumulator = 0.0f;
	float SeasonGrowth = 1.0f;

	// Inclusive cell range InitializeGrid fills.
	void GetGridBounds(FIntPoint& OutMin, FIntPoint& OutMax) const;

	static bool PlotContains(const FPlotData& Plot, const FIntPoint Position);
	static ETileType TileTypeForPlot(const EPlotType Type);
	class UInstancedStaticMeshComponent* FindOrMakeBorderMesh(const EPlotType Type);
	UStaticMesh* GetMeshForType(const ETileType Type) const;
	void RefreshTileVisual(const FIntPoint Position);
	void RefreshPlotTiles(const FPlotData& Plot);
	void RefreshCropVisual(const FIntPoint Position);

	void UpdateTile(const FIntPoint Position, FTileData& Tile, float DeltaTime);
	void WaterAround(const FPlotData& Plot, int32 Radius);
	void HarvestAround(const FPlotData& Plot, int32 Radius);
	
	UMaterialInterface* GetMaterialForType(const ETileType Type) const;
};