#include "Buildings/FarmRoad.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

AFarmRoad::AFarmRoad()
{
	PrimaryActorTick.bCanEverTick = false;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Tiles = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Tiles"));
	Tiles->SetupAttachment(RootComponent);
	Tiles->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Tiles->SetCanEverAffectNavigation(false);
	Tiles->SetCastShadow(false);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Plane(TEXT("/Engine/BasicShapes/Plane.Plane"));
	if (Plane.Succeeded()) Tiles->SetStaticMesh(Plane.Object);
}

void AFarmRoad::LayOut(FIntPoint Size, float CellSize, UMaterialInterface* Surface)
{
	if (!Tiles) return;
	Tiles->ClearInstances();
	if (Surface) Tiles->SetMaterial(0, Surface);
	const float Scale = CellSize / 100.0f;
	// Just above the ground, so it never flickers with the tiles under it.
	const FVector Start(-(Size.X - 1) * CellSize * 0.5f, -(Size.Y - 1) * CellSize * 0.5f, 1.5f);
	for (int32 X = 0; X < Size.X; ++X)
	{
		for (int32 Y = 0; Y < Size.Y; ++Y)
		{
			// Each tile turned a quarter more than the last, so the pattern doesn't repeat in rows.
			const FRotator Turn(0.0f, 90.0f * ((X * 3 + Y * 7) % 4), 0.0f);
			Tiles->AddInstance(FTransform(Turn, Start + FVector(X * CellSize, Y * CellSize, 0.0f), FVector(Scale, Scale, 1.0f)));
		}
	}
}

int32 AFarmRoad::GetTileCount() const
{
	return Tiles ? Tiles->GetInstanceCount() : 0;
}
