#include "Environment/FarmPrecipitation.h"

#include "Camera/PlayerCameraManager.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PostProcessComponent.h"
#include "Buildings/FarmGreenhouse.h"
#include "EngineUtils.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

namespace Precipitation
{
	// The box drops fall through, in cm: wide enough to fill the top-down view.
	const FVector BoxSize(5200.0f, 5200.0f, 1500.0f);

	struct FLook
	{
		int32 Count;
		FVector2D Size;		// Width and height of one drop, cm.
		float Speed;		// cm/s down.
		float Sway;			// cm of side-to-side drift.
		FLinearColor Color;
		float Opacity;
	};

	FLook LookOf(EFarmPrecipitationKind Kind)
	{
		switch (Kind)
		{
		case EFarmPrecipitationKind::Rain:  return { 4200, FVector2D(2.2f, 80.0f), 1500.0f, 0.0f, FLinearColor(0.78f, 0.85f, 0.95f), 0.28f };
		case EFarmPrecipitationKind::Storm: return { 6500, FVector2D(2.6f, 110.0f), 2100.0f, 0.0f, FLinearColor(0.74f, 0.8f, 0.9f), 0.32f };
		case EFarmPrecipitationKind::Snow:  return { 3200, FVector2D(16.0f, 16.0f), 160.0f, 60.0f, FLinearColor(1.0f, 1.0f, 1.0f), 1.0f };
		default: return { 0, FVector2D::ZeroVector, 0.0f, 0.0f, FLinearColor::White, 0.0f };
		}
	}
}

AFarmPrecipitation::AFarmPrecipitation()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bTickEvenWhenPaused = false;
	SetActorEnableCollision(false);
	Drops = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Drops"));
	SetRootComponent(Drops);
	Drops->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Drops->SetCastShadow(false);
	Drops->SetCanEverAffectNavigation(false);
	Drops->SetMobility(EComponentMobility::Movable);
	Grade = CreateDefaultSubobject<UPostProcessComponent>(TEXT("Grade"));
	Grade->SetupAttachment(Drops);
	Grade->bUnbound = true;
	Grade->BlendWeight = 0.0f;
	FPostProcessSettings& Grey = Grade->Settings;
	Grey.bOverride_AutoExposureBias = true;
	Grey.AutoExposureBias = -1.1f;
	Grey.bOverride_ColorSaturation = true;
	Grey.ColorSaturation = FVector4(0.7f, 0.7f, 0.7f, 1.0f);
	Grey.bOverride_ColorGain = true;
	Grey.ColorGain = FVector4(0.92f, 0.97f, 1.06f, 1.0f);
	Grey.bOverride_ColorContrast = true;
	Grey.ColorContrast = FVector4(0.92f, 0.92f, 0.92f, 1.0f);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Plane(TEXT("/Engine/BasicShapes/Plane.Plane"));
	if (Plane.Succeeded()) Drops->SetStaticMesh(Plane.Object);
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Look(TEXT("/Game/_Main/Environment/Weather/M_Precipitation.M_Precipitation"));
	if (Look.Succeeded()) Drops->SetMaterial(0, Look.Object);
}

void AFarmPrecipitation::BeginPlay()
{
	Super::BeginPlay();
	if (UMaterialInterface* Base = Drops->GetMaterial(0)) Material = UMaterialInstanceDynamic::Create(Base, this);
	if (Material) Drops->SetMaterial(0, Material);
	// The box is moved with the camera, so the bounds must cover it wherever the drops are.
	Drops->SetBoundsScale(4.0f);
	Rebuild();
}

void AFarmPrecipitation::SetKind(EFarmPrecipitationKind NewKind)
{
	if (Kind == NewKind) return;
	Kind = NewKind;
	Rebuild();
}

void AFarmPrecipitation::SetOvercast(float Amount, float Flash)
{
	if (!Grade) return;
	Grade->BlendWeight = FMath::Clamp(Amount, 0.0f, 1.0f);
	// Lightning: the exposure jumps up for a moment.
	Grade->Settings.AutoExposureBias = -1.1f + Flash * 2.5f;
}

int32 AFarmPrecipitation::GetDropCount() const
{
	return Drops ? Drops->GetInstanceCount() : 0;
}

void AFarmPrecipitation::Rebuild()
{
	if (!Drops) return;
	const Precipitation::FLook Look = Precipitation::LookOf(Kind);
	Drops->ClearInstances();
	Places.Reset();
	Phases.Reset();
	// Only the drops hide: the overcast grade stays on whatever falls, or doesn't.
	Drops->SetVisibility(Look.Count > 0, false);
	if (Look.Count == 0) return;
	if (Material)
	{
		Material->SetVectorParameterValue(TEXT("Color"), Look.Color);
		Material->SetScalarParameterValue(TEXT("Opacity"), Look.Opacity);
		Material->SetScalarParameterValue(TEXT("Round"), Kind == EFarmPrecipitationKind::Snow ? 1.0f : 0.0f);
	}
	FRandomStream Stream(1234 + static_cast<int32>(Kind));
	TArray<FTransform> Start;
	Start.Reserve(Look.Count);
	for (int32 Index = 0; Index < Look.Count; ++Index)
	{
		Places.Add(FVector(Stream.FRand(), Stream.FRand(), Stream.FRand()));
		Phases.Add(Stream.FRandRange(0.0f, 2.0f * PI));
		Start.Add(FTransform::Identity);
	}
	Drops->AddInstances(Start, false);
	UpdateDrops(0.0f);
}

bool AFarmPrecipitation::FindCentre(FVector& Centre, FRotator& View) const
{
	const APlayerController* PC = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;
	if (!PC || !PC->PlayerCameraManager) return false;
	View = PC->PlayerCameraManager->GetCameraRotation();
	const FVector Camera = PC->PlayerCameraManager->GetCameraLocation();
	// Centre the box on the ground the camera looks at, not on the camera itself.
	const APawn* Pawn = PC->GetPawn();
	Centre = Pawn ? Pawn->GetActorLocation() : Camera + View.Vector() * 1500.0f;
	return true;
}

void AFarmPrecipitation::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	UpdateDrops(DeltaTime);
}

void AFarmPrecipitation::UpdateDrops(float DeltaTime)
{
	if (Kind == EFarmPrecipitationKind::None || Places.IsEmpty() || !Drops) return;
	Time += DeltaTime;
	FVector Centre;
	FRotator View;
	if (!FindCentre(Centre, View)) return;
	const Precipitation::FLook Look = Precipitation::LookOf(Kind);
	const FVector& Box = Precipitation::BoxSize;
	const float Fall = Look.Speed / Box.Z;
	// Each drop is a flat quad turned to face the camera: its X axis along the
	// fall (its length), its Z axis back towards the camera. The plane mesh is 100 cm square.
	// The camera looks steeply down, so a streak stood upright would shrink to a dot: lay each one
	// along the screen's up instead, tilted a touch so the rain slants.
	const FVector Facing = -View.Vector();
	const FVector ScreenUp = FRotationMatrix(View).GetUnitAxis(EAxis::Z);
	const FVector Along = (ScreenUp + FRotationMatrix(View).GetUnitAxis(EAxis::Y) * (Kind == EFarmPrecipitationKind::Snow ? 0.0f : 0.12f)).GetSafeNormal();
	const FQuat Turn = FRotationMatrix::MakeFromZX(Facing, Along).ToQuat();
	const FVector Scale(Look.Size.Y / 100.0f, Look.Size.X / 100.0f, 1.0f);
	const FVector Corner = Centre - FVector(Box.X * 0.5f, Box.Y * 0.5f, 300.0f);

	TArray<FBox> Shelters;
	for (TActorIterator<AFarmGreenhouse> It(GetWorld()); It; ++It) Shelters.Add(It->GetShelter());
	TArray<FTransform> Moved;
	Moved.SetNum(Places.Num());
	for (int32 Index = 0; Index < Places.Num(); ++Index)
	{
		FVector& Place = Places[Index];
		Place.Z -= Fall * DeltaTime;
		if (Place.Z < 0.0f) Place.Z += 1.0f;
		FVector World = Corner + FVector(Place.X * Box.X, Place.Y * Box.Y, Place.Z * Box.Z);
		if (Look.Sway > 0.0f)
		{
			World.X += FMath::Sin(Time * 1.3f + Phases[Index]) * Look.Sway;
			World.Y += FMath::Cos(Time * 0.9f + Phases[Index]) * Look.Sway;
		}
		// Nothing falls under a greenhouse roof.
		bool bSheltered = false;
		for (const FBox& Roof : Shelters) bSheltered |= Roof.IsInsideOrOn(World);
		Moved[Index] = FTransform(Turn, World, bSheltered ? FVector::ZeroVector : Scale);
	}
	Drops->BatchUpdateInstancesTransforms(0, Moved, true, true, true);
}
