#include "Tilemap/TileWildernessComponent.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"

namespace Wilderness
{
	// "/Game/_Main/Environment/Nature/<Folder>/<asset>/StaticMeshes/<Mesh>": where the Poly Haven
	// imports keep their meshes.
	FString MeshPath(const TCHAR* Folder, const TCHAR* Asset, const TCHAR* Mesh)
	{
		return FString::Printf(TEXT("/Game/_Main/Environment/Nature/%s/%s/StaticMeshes/%s.%s"), Folder, Asset, Mesh, Mesh);
	}

	uint32 CellHash(FIntPoint Cell, int32 Seed)
	{
		return HashCombine(HashCombine(GetTypeHash(Cell.X * 73856093), GetTypeHash(Cell.Y * 19349663)), GetTypeHash(Seed));
	}

	// The whole part of Average, plus one more by chance for the rest.
	int32 RollCount(FRandomStream& Stream, float Average)
	{
		const int32 Whole = FMath::FloorToInt(Average);
		return Whole + (Stream.FRand() < Average - Whole ? 1 : 0);
	}

	// The part of the mesh that has to keep to its tile, in the mesh's own space.
	FBox Base(const FWildPlant& Plant)
	{
		FBox Box = Plant.Mesh->GetBoundingBox();
		if (Plant.TrunkRadius > 0.0f)
		{
			Box.Min.X = Box.Min.Y = -Plant.TrunkRadius;
			Box.Max.X = Box.Max.Y = Plant.TrunkRadius;
		}
		return Box;
	}

	// Stands the plant on a random spot in the Size-wide square around Centre, inside it if it fits
	// and in the middle if it doesn't: its lowest point on Centre's height, less Sink of its height.
	// Many of the meshes sit metres away from their own origin, so it goes by where the mesh is.
	FTransform Stand(const FWildPlant& Plant, FRandomStream& Stream, const FVector& Centre, float Size)
	{
		const FVector Scale(Stream.FRandRange(Plant.Scale.X, Plant.Scale.Y));
		const FRotator Turn(0.0f, Stream.FRandRange(0.0f, 360.0f), 0.0f);
		const FBox Placed = Base(Plant).TransformBy(FTransform(Turn, FVector::ZeroVector, Scale));
		const FVector Extent = Placed.GetExtent();
		const FVector Room(FMath::Max(Size * 0.5f - Extent.X, 0.0f), FMath::Max(Size * 0.5f - Extent.Y, 0.0f), 0.0f);
		FVector Location = Centre - Placed.GetCenter();
		Location.X += Stream.FRandRange(-Room.X, Room.X);
		Location.Y += Stream.FRandRange(-Room.Y, Room.Y);
		Location.Z = Centre.Z - Placed.Min.Z - Plant.Sink * (Placed.Max.Z - Placed.Min.Z);
		return FTransform(Turn, Location, Scale);
	}
}

UTileWildernessComponent::UTileWildernessComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	using namespace Wilderness;
	const float Near = 9000.0f;	// Small things are only seen close up: the camera looks down from ~10 m.

	const float IslandTrunk = 40.0f;	// How far the trees' trunks and roots reach, as modelled.
	const float SmallTrunk = 10.0f;

	// Grass and weeds cover a wild tile; flowers, ferns and low shrubs dot it.
	for (const TCHAR* Clump : { TEXT("a"), TEXT("b"), TEXT("c"), TEXT("d"), TEXT("e") })
	{
		const FString Name = FString::Printf(TEXT("grass_medium_02_%s"), Clump);
		AddWild(Plants, *MeshPath(TEXT("GrassMedium02"), TEXT("grass_medium_02"), *Name), 4.5f, FVector2D(2.0f, 3.4f), 0.05f, false, Near);
	}
	for (const TCHAR* Nettle : { TEXT("medium_a"), TEXT("medium_b"), TEXT("tall_a"), TEXT("tall_b") })
	{
		const FString Name = FString::Printf(TEXT("nettle_plant_%s_LOD0"), Nettle);
		AddWild(Plants, *MeshPath(TEXT("NettlePlant"), TEXT("nettle_plant"), *Name), 0.5f, FVector2D(2.0f, 3.5f), 0.0f, false, Near);
	}
	for (const TCHAR* Flower : { TEXT("a"), TEXT("b"), TEXT("c"), TEXT("d"), TEXT("e") })
	{
		const FString Name = FString::Printf(TEXT("dandelion_01_%s_LOD0"), Flower);
		AddWild(Plants, *MeshPath(TEXT("Dandelion01"), TEXT("dandelion_01"), *Name), 0.25f, FVector2D(1.2f, 2.0f), 0.0f, false, Near);
	}
	for (const TCHAR* Fern : { TEXT("a"), TEXT("b"), TEXT("c"), TEXT("d") })
	{
		const FString Name = FString::Printf(TEXT("fern_02_%s"), Fern);
		AddWild(Plants, *MeshPath(TEXT("Fern02"), TEXT("fern_02"), *Name), 0.06f, FVector2D(0.8f, 1.4f), 0.0f, true, Near);
	}
	AddWild(Plants, *MeshPath(TEXT("Shrub04"), TEXT("shrub_04"), TEXT("shrub_04")), 0.12f, FVector2D(1.5f, 2.5f), 0.0f, false, Near);
	AddWild(Plants, *MeshPath(TEXT("Stone01"), TEXT("stone_01"), TEXT("stone_01")), 0.25f, FVector2D(1.0f, 3.0f), 0.3f, true, Near);

	// Now and then something bigger: a bush, a rock, a stump, a fallen log or a tree.
	for (const TCHAR* Shrub : { TEXT("a"), TEXT("b"), TEXT("c"), TEXT("d") })
	{
		const FString Name = FString::Printf(TEXT("shrub_02_%s"), Shrub);
		AddWild(Plants, *MeshPath(TEXT("Shrub02"), TEXT("shrub_02"), *Name), 0.025f, FVector2D(0.7f, 1.2f), 0.0f, true, 0.0f);
	}
	for (const TCHAR* Rock : { TEXT("07"), TEXT("08"), TEXT("09"), TEXT("10"), TEXT("11"), TEXT("12"), TEXT("13") })
	{
		const FString Name = FString::Printf(TEXT("rock_moss_set_02_rock%s"), Rock);
		AddWild(Plants, *MeshPath(TEXT("RockMossSet02"), TEXT("rock_moss_set_02"), *Name), 0.004f, FVector2D(0.5f, 1.0f), 0.25f, true, 0.0f);
	}
	for (const TCHAR* Rock : { TEXT("01"), TEXT("02"), TEXT("03"), TEXT("04"), TEXT("05"), TEXT("06") })
	{
		const FString Name = FString::Printf(TEXT("rock_moss_set_01_rock%s"), Rock);
		AddWild(Plants, *MeshPath(TEXT("RockMossSet01"), TEXT("rock_moss_set_01"), *Name), 0.0015f, FVector2D(0.5f, 0.9f), 0.3f, true, 0.0f);
	}
	AddWild(Plants, *MeshPath(TEXT("Boulder01"), TEXT("boulder_01"), TEXT("boulder_01")), 0.003f, FVector2D(0.6f, 1.1f), 0.25f, true, 0.0f);
	AddWild(Plants, *MeshPath(TEXT("TreeStump01"), TEXT("tree_stump_01"), TEXT("tree_stump_01")), 0.006f, FVector2D(0.5f, 0.8f), 0.1f, true, 0.0f);
	AddWild(Plants, *MeshPath(TEXT("DeadTreeTrunk"), TEXT("dead_tree_trunk"), TEXT("dead_tree_trunk")), 0.004f, FVector2D(0.8f, 1.2f), 0.2f, true, 0.0f);
	AddWild(Plants, *MeshPath(TEXT("IslandTree02"), TEXT("island_tree_02"), TEXT("island_tree_02")), 0.007f, FVector2D(2.0f, 3.0f), 0.0f, true, 0.0f, IslandTrunk);
	AddWild(Plants, *MeshPath(TEXT("TreeSmall02"), TEXT("tree_small_02"), TEXT("tree_small_02")), 0.009f, FVector2D(1.6f, 2.6f), 0.0f, true, 0.0f, SmallTrunk);

	// The tree line outside the grid: per 100 m².
	AddWild(BorderPlants, *MeshPath(TEXT("IslandTree02"), TEXT("island_tree_02"), TEXT("island_tree_02")), 0.9f, FVector2D(2.2f, 3.6f), 0.0f, true, 0.0f, IslandTrunk);
	AddWild(BorderPlants, *MeshPath(TEXT("TreeSmall02"), TEXT("tree_small_02"), TEXT("tree_small_02")), 1.1f, FVector2D(1.8f, 3.0f), 0.0f, true, 0.0f, SmallTrunk);
	for (const TCHAR* Shrub : { TEXT("a"), TEXT("b"), TEXT("c"), TEXT("d") })
	{
		const FString Name = FString::Printf(TEXT("shrub_02_%s"), Shrub);
		AddWild(BorderPlants, *MeshPath(TEXT("Shrub02"), TEXT("shrub_02"), *Name), 0.5f, FVector2D(0.8f, 1.5f), 0.0f, true, 0.0f);
	}
}

void UTileWildernessComponent::AddWild(TArray<FWildPlant>& List, const TCHAR* Path, float PerTile, FVector2D Scale, float Sink, bool bShadow, float Cull, float TrunkRadius)
{
	ConstructorHelpers::FObjectFinder<UStaticMesh> Finder(Path);
	if (!Finder.Succeeded()) return;
	FWildPlant& Plant = List.AddDefaulted_GetRef();
	Plant.Mesh = Finder.Object;
	Plant.PerTile = PerTile;
	Plant.Scale = Scale;
	Plant.Sink = Sink;
	Plant.bCastShadow = bShadow;
	Plant.CullDistance = Cull;
	Plant.TrunkRadius = TrunkRadius;
}

UInstancedStaticMeshComponent* UTileWildernessComponent::MakeMesh(const FWildPlant& Plant)
{
	UInstancedStaticMeshComponent* Mesh = NewObject<UInstancedStaticMeshComponent>(GetOwner());
	Mesh->SetupAttachment(this);
	Mesh->SetStaticMesh(Plant.Mesh);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mesh->SetCanEverAffectNavigation(false);
	Mesh->SetCastShadow(Plant.bCastShadow);
	if (Plant.CullDistance > 0.0f) Mesh->SetCullDistances(FMath::RoundToInt(Plant.CullDistance * 0.8f), FMath::RoundToInt(Plant.CullDistance));
	Mesh->RegisterComponent();
	return Mesh;
}

void UTileWildernessComponent::PlanCell(FIntPoint Cell, TArray<TPair<int32, FTransform>>& Out) const
{
	FRandomStream Stream(static_cast<int32>(Wilderness::CellHash(Cell, Seed)));
	const FVector Centre((Cell.X + 0.5f) * CellSize, (Cell.Y + 0.5f) * CellSize, GroundZ);
	for (int32 Index = 0; Index < Plants.Num(); ++Index)
	{
		const FWildPlant& Plant = Plants[Index];
		if (!Plant.Mesh) continue;
		const int32 Count = Wilderness::RollCount(Stream, Plant.PerTile);
		for (int32 Each = 0; Each < Count; ++Each) Out.Emplace(Index, Wilderness::Stand(Plant, Stream, Centre, CellSize));
	}
}

void UTileWildernessComponent::Populate(FIntPoint Min, FIntPoint Max, float InCellSize, float InGroundZ, TFunctionRef<bool(FIntPoint)> Wild)
{
	Reset();
	CellSize = FMath::Max(InCellSize, 1.0f);
	GroundZ = InGroundZ;
	PopulatedMin = Min;
	PopulatedMax = Max;
	bPopulated = true;

	// Plan every wild cell, then add each mesh's instances in one go.
	TArray<TArray<FTransform>> PerMesh;
	PerMesh.SetNum(Plants.Num());
	TArray<TPair<int32, FTransform>> Planned;
	for (int32 X = Min.X; X <= Max.X; ++X)
	{
		for (int32 Y = Min.Y; Y <= Max.Y; ++Y)
		{
			const FIntPoint Cell(X, Y);
			if (!Wild(Cell)) continue;
			Planned.Reset();
			PlanCell(Cell, Planned);
			FCellPlants& Record = Cells.Add(Cell);
			for (const TPair<int32, FTransform>& Pair : Planned)
			{
				Record.Instances.Emplace(Pair.Key, PerMesh[Pair.Key].Num());
				Record.Transforms.Add(Pair.Value);
				PerMesh[Pair.Key].Add(Pair.Value);
			}
		}
	}
	for (int32 Index = 0; Index < Plants.Num(); ++Index)
	{
		UInstancedStaticMeshComponent* Mesh = Plants[Index].Mesh ? MakeMesh(Plants[Index]) : nullptr;
		PlantMeshes.Add(Mesh);
		if (Mesh && !PerMesh[Index].IsEmpty()) Mesh->AddInstances(PerMesh[Index], false);
	}

	// The band outside the grid, in squares of 10 m.
	const float Square = 1000.0f;
	const FVector2D Inner(Min.X * CellSize, Min.Y * CellSize);
	const FVector2D Outer((Max.X + 1) * CellSize, (Max.Y + 1) * CellSize);
	TArray<TArray<FTransform>> BorderPerMesh;
	BorderPerMesh.SetNum(BorderPlants.Num());
	for (float X = Inner.X - BorderDepth; X < Outer.X + BorderDepth; X += Square)
	{
		for (float Y = Inner.Y - BorderDepth; Y < Outer.Y + BorderDepth; Y += Square)
		{
			// Only squares wholly outside the grid.
			if (X + Square > Inner.X && X < Outer.X && Y + Square > Inner.Y && Y < Outer.Y) continue;
			FRandomStream Stream(static_cast<int32>(Wilderness::CellHash(FIntPoint(FMath::RoundToInt(X), FMath::RoundToInt(Y)), Seed + 1)));
			for (int32 Index = 0; Index < BorderPlants.Num(); ++Index)
			{
				const FWildPlant& Plant = BorderPlants[Index];
				if (!Plant.Mesh) continue;
				const int32 Count = Wilderness::RollCount(Stream, Plant.PerTile);
				const FVector Centre(X + Square * 0.5f, Y + Square * 0.5f, GroundZ);
				for (int32 Each = 0; Each < Count; ++Each) BorderPerMesh[Index].Add(Wilderness::Stand(Plant, Stream, Centre, Square));
			}
		}
	}
	for (int32 Index = 0; Index < BorderPlants.Num(); ++Index)
	{
		UInstancedStaticMeshComponent* Mesh = BorderPlants[Index].Mesh ? MakeMesh(BorderPlants[Index]) : nullptr;
		BorderMeshes.Add(Mesh);
		if (Mesh && !BorderPerMesh[Index].IsEmpty()) Mesh->AddInstances(BorderPerMesh[Index], false);
	}
}

bool UTileWildernessComponent::IsPopulatedFor(FIntPoint Min, FIntPoint Max, float InCellSize, float InGroundZ) const
{
	return bPopulated && PopulatedMin == Min && PopulatedMax == Max
		&& FMath::IsNearlyEqual(CellSize, FMath::Max(InCellSize, 1.0f)) && FMath::IsNearlyEqual(GroundZ, InGroundZ);
}

void UTileWildernessComponent::SetCellWild(FIntPoint Cell, bool bWild)
{
	if (!bPopulated) return;
	FCellPlants* Record = Cells.Find(Cell);
	if (!Record)
	{
		if (!bWild) return;
		// Turned wild after the land was grown: grow this cell now.
		TArray<TPair<int32, FTransform>> Planned;
		PlanCell(Cell, Planned);
		Record = &Cells.Add(Cell);
		for (const TPair<int32, FTransform>& Pair : Planned)
		{
			UInstancedStaticMeshComponent* Mesh = PlantMeshes.IsValidIndex(Pair.Key) ? PlantMeshes[Pair.Key].Get() : nullptr;
			if (!Mesh) continue;
			Record->Instances.Emplace(Pair.Key, Mesh->AddInstance(Pair.Value, false));
			Record->Transforms.Add(Pair.Value);
		}
		return;
	}
	if (Record->bShown == bWild) return;
	Record->bShown = bWild;
	// Hidden plants shrink to nothing, so every other instance keeps its index.
	const FTransform Gone(FQuat::Identity, FVector::ZeroVector, FVector::ZeroVector);
	for (int32 Each = 0; Each < Record->Instances.Num(); ++Each)
	{
		const FIntPoint& Instance = Record->Instances[Each];
		UInstancedStaticMeshComponent* Mesh = PlantMeshes.IsValidIndex(Instance.X) ? PlantMeshes[Instance.X].Get() : nullptr;
		if (Mesh) Mesh->UpdateInstanceTransform(Instance.Y, bWild ? Record->Transforms[Each] : Gone, false, true, true);
	}
}

void UTileWildernessComponent::Reset()
{
	for (UInstancedStaticMeshComponent* Mesh : PlantMeshes)
	{
		if (Mesh) Mesh->DestroyComponent();
	}
	for (UInstancedStaticMeshComponent* Mesh : BorderMeshes)
	{
		if (Mesh) Mesh->DestroyComponent();
	}
	PlantMeshes.Reset();
	BorderMeshes.Reset();
	Cells.Reset();
	bPopulated = false;
}

int32 UTileWildernessComponent::GetShownCount(FIntPoint Cell) const
{
	const FCellPlants* Record = Cells.Find(Cell);
	return Record && Record->bShown ? Record->Instances.Num() : 0;
}

TArray<FBox2D> UTileWildernessComponent::GetFootprints(FIntPoint Cell) const
{
	TArray<FBox2D> Result;
	const FCellPlants* Record = Cells.Find(Cell);
	if (!Record || !Record->bShown) return Result;
	for (int32 Each = 0; Each < Record->Instances.Num(); ++Each)
	{
		const FBox Box = Wilderness::Base(Plants[Record->Instances[Each].X]).TransformBy(Record->Transforms[Each]);
		Result.Emplace(FVector2D(Box.Min), FVector2D(Box.Max));
	}
	return Result;
}

int32 UTileWildernessComponent::GetInstanceCount() const
{
	int32 Count = 0;
	for (const UInstancedStaticMeshComponent* Mesh : PlantMeshes)
	{
		if (Mesh) Count += Mesh->GetInstanceCount();
	}
	for (const UInstancedStaticMeshComponent* Mesh : BorderMeshes)
	{
		if (Mesh) Count += Mesh->GetInstanceCount();
	}
	return Count;
}
