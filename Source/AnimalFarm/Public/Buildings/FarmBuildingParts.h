#pragma once

#include "CoreMinimal.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Actor.h"

// Helpers the farm's buildings share to put themselves together from prop meshes. One copy
// here, so files that end up in the same unity build don't define them twice.
namespace FarmBuildingParts
{
	// The relative transform that scales Mesh to Size (in the mesh's own axes), turns it by
	// Rotation, and centres its bounds on Centre.
	inline FTransform FitTransform(const UStaticMesh* Mesh, const FVector& Size, const FVector& Centre, const FQuat& Rotation = FQuat::Identity)
	{
		if (!Mesh) return FTransform(Rotation, Centre);
		const FBox Bounds = Mesh->GetBoundingBox();
		const FVector MeshSize = Bounds.GetSize();
		const FVector Scale(Size.X / FMath::Max(MeshSize.X, 1.0), Size.Y / FMath::Max(MeshSize.Y, 1.0), Size.Z / FMath::Max(MeshSize.Z, 1.0));
		return FTransform(Rotation, Centre - Rotation.RotateVector(Bounds.GetCenter() * Scale), Scale);
	}

	// Like FitTransform, but stands the mesh on Base (its lowest point there) instead of centring it.
	inline FTransform FitStanding(const UStaticMesh* Mesh, const FVector& Size, const FVector& Base, const FQuat& Rotation = FQuat::Identity)
	{
		return FitTransform(Mesh, Size, Base + Rotation.RotateVector(FVector(0.0f, 0.0f, Size.Z * 0.5f)), Rotation);
	}

	// Fits a component's own mesh with FitTransform.
	inline void FitMesh(UStaticMeshComponent* Component, const FVector& Size, const FVector& Centre, const FQuat& Rotation = FQuat::Identity)
	{
		if (Component && Component->GetStaticMesh()) Component->SetRelativeTransform(FitTransform(Component->GetStaticMesh(), Size, Centre, Rotation));
	}

	// A mesh part for a building's constructor. Blocking parts stop the player and take the
	// interact trace; the rest are decoration.
	inline UStaticMeshComponent* MakePart(AActor* Owner, FName Name, USceneComponent* Parent, UStaticMesh* Mesh, bool bBlocks)
	{
		UStaticMeshComponent* Part = Owner->CreateDefaultSubobject<UStaticMeshComponent>(Name);
		Part->SetupAttachment(Parent);
		Part->SetCollisionProfileName(bBlocks ? UCollisionProfile::BlockAll_ProfileName : UCollisionProfile::NoCollision_ProfileName);
		Part->CanCharacterStepUpOn = ECB_No;
		if (Mesh) Part->SetStaticMesh(Mesh);
		return Part;
	}

	// The flat distance between two boxes on the ground, 0 when they touch or overlap.
	inline float FlatGap(const FBox2D& A, const FBox2D& B)
	{
		const float GapX = FMath::Max3(0.0, A.Min.X - B.Max.X, B.Min.X - A.Max.X);
		const float GapY = FMath::Max3(0.0, A.Min.Y - B.Max.Y, B.Min.Y - A.Max.Y);
		return FMath::Sqrt(GapX * GapX + GapY * GapY);
	}
}
