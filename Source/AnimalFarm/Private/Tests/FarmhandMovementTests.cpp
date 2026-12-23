#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Animation/AnimSequenceBase.h"
#include "Components/SkeletalMeshComponent.h"
#include "Core/FarmNavigationSubsystem.h"
#include "NPC/Farmhand.h"
#include "Character/FarmerAnimInstance.h"
#include "NiagaraSystem.h"
#include "Tilemap/TileGrid.h"
#include "VFX/FarmEffectsSettings.h"
#include "VFX/FarmEffectsSubsystem.h"

// The farmhand's walk matches their speed, so their feet don't slide (Anim_Walk's
// planted foot moves at about 136 cm/s at rate 1, before the mesh's 0.92 scale).
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFarmhandAnimationTest, "AnimalFarm.Farmhands.Animation",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FFarmhandAnimationTest::RunTest(const FString& Parameters)
{
	const AFarmhand* Defaults = GetDefault<AFarmhand>();
	// Animation instances live inside a skeletal mesh component.
	UFarmerAnimInstance* Anim = NewObject<UFarmerAnimInstance>(NewObject<USkeletalMeshComponent>());
	Anim->IdleAnimation = Defaults->IdleAnimation;
	Anim->WalkAnimation = Defaults->WalkAnimation;
	Anim->WalkStrideSpeed = Defaults->WalkStrideSpeed;
	if (!TestNotNull(TEXT("Farmhands have a walk clip"), Anim->WalkAnimation.Get())) return false;

	TestEqual(TEXT("They start standing"), Anim->GetMoveWeight(), 0.0f);
	for (int32 Frame = 0; Frame < 30; ++Frame) Anim->StepAnimation(1.0f / 30.0f, Defaults->WalkSpeed);
	TestEqual(TEXT("Walking blends fully into the walk"), Anim->GetMoveWeight(), 1.0f);
	TestEqual(TEXT("The walk plays at speed over stride, so the feet keep pace"),
		Anim->GetWalkPlayRate(), Defaults->WalkSpeed / Defaults->WalkStrideSpeed, 0.01f);

	for (int32 Frame = 0; Frame < 30; ++Frame) Anim->StepAnimation(1.0f / 30.0f, 0.0f);
	TestEqual(TEXT("Stopping blends back to idle"), Anim->GetMoveWeight(), 0.0f);

	UAnimSequenceBase* Grab = Defaults->HarvestAnimation;
	if (!TestNotNull(TEXT("Farmhands have a harvest clip"), Grab)) return false;
	Anim->PlayAction(Grab, 2.0f);
	TestTrue(TEXT("The harvest plays"), Anim->IsPlayingAction());
	Anim->StepAnimation(0.05f, 0.0f);
	TestTrue(TEXT("It fades in"), Anim->IsPlayingAction());
	Anim->StepAnimation(Grab->GetPlayLength() / 2.0f, 0.0f);
	TestFalse(TEXT("It ends after its length at its rate"), Anim->IsPlayingAction());
	return true;
}

// The navmesh covers the whole grid with room to walk round its edge.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFarmNavigationBoundsTest, "AnimalFarm.Farmhands.NavigationBounds",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FFarmNavigationBoundsTest::RunTest(const FString& Parameters)
{
	const ATileGrid* Grid = GetDefault<ATileGrid>();
	const FBox Box = UFarmNavigationSubsystem::GetGridBounds(*Grid);
	const float Margin = UFarmNavigationSubsystem::Margin;
	TestEqual(TEXT("Starts a margin before the grid in X"), Box.Min.X, double(-Margin), 0.1);
	TestEqual(TEXT("Starts a margin before the grid in Y"), Box.Min.Y, double(-Margin), 0.1);
	TestEqual(TEXT("Ends a margin past the grid in X"), Box.Max.X, double(Grid->Width * Grid->CellSize + Margin), 0.1);
	TestEqual(TEXT("Ends a margin past the grid in Y"), Box.Max.Y, double(Grid->Length * Grid->CellSize + Margin), 0.1);
	TestTrue(TEXT("Covers above and below the ground"), Box.Min.Z < 0.0 && Box.Max.Z > 0.0);
	return true;
}

// Every effect has a Niagara system that loads, and playing without a world does nothing.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFarmEffectsSettingsTest, "AnimalFarm.Effects.Settings",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FFarmEffectsSettingsTest::RunTest(const FString& Parameters)
{
	const UEnum* Enum = StaticEnum<EFarmEffect>();
	for (int32 Index = 0; Index < Enum->NumEnums() - 1; ++Index)
	{
		const EFarmEffect Effect = static_cast<EFarmEffect>(Enum->GetValueByIndex(Index));
		const FString Name = Enum->GetNameStringByIndex(Index);
		const FFarmEffectSettings* Entry = UFarmEffectsSettings::Get()->Effects.Find(Effect);
		if (!TestNotNull(FString::Printf(TEXT("%s has settings"), *Name), Entry)) continue;
		TestNotNull(FString::Printf(TEXT("%s's Niagara system loads"), *Name), UFarmEffectsSubsystem::GetEffectSystem(Effect));
		TestTrue(FString::Printf(TEXT("%s has a positive scale"), *Name), Entry->Scale > 0.0f);
	}
	TestNull(TEXT("No world, no effect"), UFarmEffectsSubsystem::PlayAtLocation(nullptr, EFarmEffect::Harvest, FVector::ZeroVector));
	return true;
}

#endif
