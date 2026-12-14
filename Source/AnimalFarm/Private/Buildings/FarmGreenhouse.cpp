#include "Buildings/FarmGreenhouse.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

namespace GreenhouseParts
{
	UInstancedStaticMeshComponent* MakeParts(AActor* Owner, const TCHAR* Name, USceneComponent* Parent)
	{
		UInstancedStaticMeshComponent* Parts = Owner->CreateDefaultSubobject<UInstancedStaticMeshComponent>(Name);
		Parts->SetupAttachment(Parent);
		// Solid to the player and farmhands (whose navmesh goes round it and in by the door), but
		// not to the camera or to look traces, which see through the glass.
		Parts->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		Parts->SetCollisionObjectType(ECC_WorldStatic);
		Parts->SetCollisionResponseToAllChannels(ECR_Block);
		Parts->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
		Parts->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);
		Parts->SetCanEverAffectNavigation(true);
		return Parts;
	}

	// A box (the engine cube is 100 cm) of Size centred at Centre, turned by Rotation.
	FTransform Box(const FVector& Centre, const FVector& Size, const FRotator& Rotation = FRotator::ZeroRotator)
	{
		return FTransform(Rotation, Centre, Size / 100.0f);
	}
}

AFarmGreenhouse::AFarmGreenhouse()
{
	PrimaryActorTick.bCanEverTick = false;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Frame = GreenhouseParts::MakeParts(this, TEXT("Frame"), RootComponent);
	Glass = GreenhouseParts::MakeParts(this, TEXT("Glass"), RootComponent);
	// The panes are see-through: no shadow on the crops beneath.
	Glass->SetCastShadow(false);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (Cube.Succeeded())
	{
		Frame->SetStaticMesh(Cube.Object);
		Glass->SetStaticMesh(Cube.Object);
	}
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> FrameLook(TEXT("/Game/_Main/Environment/Buildings/M_GreenhouseFrame.M_GreenhouseFrame"));
	if (FrameLook.Succeeded()) Frame->SetMaterial(0, FrameLook.Object);
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> GlassLook(TEXT("/Game/_Main/Environment/Buildings/M_Glass.M_Glass"));
	if (GlassLook.Succeeded()) Glass->SetMaterial(0, GlassLook.Object);

	LayOut(FVector2D(400.0f, 300.0f));
}

int32 AFarmGreenhouse::GetPaneCount() const
{
	return Glass ? Glass->GetInstanceCount() : 0;
}

void AFarmGreenhouse::LayOut(FVector2D Footprint, float CellSize)
{
	using GreenhouseParts::Box;
	CellSize = FMath::Max(CellSize, 10.0f);
	Footprint = FVector2D(FMath::Max(Footprint.X, CellSize), FMath::Max(Footprint.Y, CellSize));
	if (!Frame || !Glass) return;
	Frame->ClearInstances();
	Glass->ClearInstances();

	// Walls stand just inside the footprint, so neighbours don't touch; the ridge runs along X.
	const FVector2D Half = Footprint * 0.5f - FVector2D(CellSize * 0.04f);
	const float Wall = CellSize * 0.72f;
	const float Rise = FMath::Min(Half.Y, CellSize * 1.4f) * 0.55f;
	const float Beam = FMath::Max(CellSize * 0.035f, 4.0f);
	const float Pane = 1.5f;
	Extent = FVector(Half.X, Half.Y, Wall + Rise);

	// Posts at the corners and about every tile along each wall, with beams round the top
	// and the bottom.
	const int32 PostsX = FMath::Max(FMath::RoundToInt(Footprint.X / CellSize), 1);
	const int32 PostsY = FMath::Max(FMath::RoundToInt(Footprint.Y / CellSize), 1);
	for (int32 I = 0; I <= PostsX; ++I)
	{
		const float X = -Half.X + 2.0f * Half.X * I / PostsX;
		for (const float Y : { -Half.Y, Half.Y }) Frame->AddInstance(Box(FVector(X, Y, Wall * 0.5f), FVector(Beam, Beam, Wall)));
		// A rafter up each side of the roof from this post to the ridge.
		const float Slope = FMath::Sqrt(Half.Y * Half.Y + Rise * Rise);
		const float Pitch = FMath::RadiansToDegrees(FMath::Atan2(Rise, Half.Y));
		Frame->AddInstance(Box(FVector(X, -Half.Y * 0.5f, Wall + Rise * 0.5f), FVector(Beam, Slope, Beam), FRotator(0.0f, 0.0f, -Pitch)));
		Frame->AddInstance(Box(FVector(X, Half.Y * 0.5f, Wall + Rise * 0.5f), FVector(Beam, Slope, Beam), FRotator(0.0f, 0.0f, Pitch)));
	}
	for (int32 I = 1; I < PostsY; ++I)
	{
		const float Y = -Half.Y + 2.0f * Half.Y * I / PostsY;
		for (const float X : { -Half.X, Half.X }) Frame->AddInstance(Box(FVector(X, Y, Wall * 0.5f), FVector(Beam, Beam, Wall)));
	}
	for (const float Z : { Beam * 0.5f, Wall })
	{
		for (const float Y : { -Half.Y, Half.Y }) Frame->AddInstance(Box(FVector(0.0f, Y, Z), FVector(Footprint.X - CellSize * 0.08f, Beam, Beam)));
		for (const float X : { -Half.X, Half.X }) Frame->AddInstance(Box(FVector(X, 0.0f, Z), FVector(Beam, 2.0f * Half.Y, Beam)));
	}
	// The ridge.
	Frame->AddInstance(Box(FVector(0.0f, 0.0f, Wall + Rise), FVector(2.0f * Half.X, Beam * 1.4f, Beam * 1.4f)));

	// Glass: the four walls, and the two roof slopes.
	Glass->AddInstance(Box(FVector(0.0f, -Half.Y, Wall * 0.5f), FVector(2.0f * Half.X, Pane, Wall)));
	Glass->AddInstance(Box(FVector(0.0f, Half.Y, Wall * 0.5f), FVector(2.0f * Half.X, Pane, Wall)));
	Glass->AddInstance(Box(FVector(-Half.X, 0.0f, Wall * 0.5f), FVector(Pane, 2.0f * Half.Y, Wall)));
	// The door end: glass either side of a doorway, with the sliding door pushed open beside it.
	const float Door = FMath::Min(CellSize * 0.9f, Half.Y);
	const float Side = Half.Y - Door * 0.5f;
	for (const float Sign : { -1.0f, 1.0f })
	{
		Glass->AddInstance(Box(FVector(Half.X, Sign * (Door * 0.5f + Side * 0.5f), Wall * 0.5f), FVector(Pane, Side, Wall)));
		Frame->AddInstance(Box(FVector(Half.X, Sign * Door * 0.5f, Wall * 0.5f), FVector(Beam * 1.4f, Beam * 1.4f, Wall)));
	}
	Glass->AddInstance(Box(FVector(Half.X + Beam * 1.5f, -Door, Wall * 0.47f), FVector(Pane, Door, Wall * 0.94f)));
	Frame->AddInstance(Box(FVector(Half.X + Beam * 1.5f, -Door, Wall * 0.94f), FVector(Beam, Door, Beam)));
	Frame->AddInstance(Box(FVector(Half.X + Beam * 1.5f, -Door * 0.5f, Wall * 0.47f), FVector(Beam, Beam, Wall * 0.94f)));
	const float Slope = FMath::Sqrt(Half.Y * Half.Y + Rise * Rise);
	const float Pitch = FMath::RadiansToDegrees(FMath::Atan2(Rise, Half.Y));
	Glass->AddInstance(Box(FVector(0.0f, -Half.Y * 0.5f, Wall + Rise * 0.5f), FVector(2.0f * Half.X, Slope, Pane), FRotator(0.0f, 0.0f, -Pitch)));
	Glass->AddInstance(Box(FVector(0.0f, Half.Y * 0.5f, Wall + Rise * 0.5f), FVector(2.0f * Half.X, Slope, Pane), FRotator(0.0f, 0.0f, Pitch)));
	// The gable ends: a stack of glass strips narrowing up to the ridge.
	const int32 Strips = 6;
	for (int32 I = 0; I < Strips; ++I)
	{
		const float Low = Rise * I / Strips;
		const float Width = 2.0f * Half.Y * (1.0f - (I + 0.5f) / Strips);
		for (const float X : { -Half.X, Half.X })
		{
			Glass->AddInstance(Box(FVector(X, 0.0f, Wall + Low + Rise / Strips * 0.5f), FVector(Pane, Width, Rise / Strips)));
		}
	}
}

FBox AFarmGreenhouse::GetShelter() const
{
	const FVector Centre = GetActorLocation();
	return FBox(Centre - FVector(Extent.X, Extent.Y, 0.0f), Centre + Extent);
}
