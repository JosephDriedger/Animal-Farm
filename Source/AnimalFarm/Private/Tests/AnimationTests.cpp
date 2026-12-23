#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Animals/AnimalPen.h"
#include "Animals/FarmAnimal.h"
#include "Animation/AnimSequenceBase.h"
#include "Character/FarmerAnimInstance.h"
#include "Character/PlayerCharacter.h"
#include "Components/ProceduralMotionComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/Engine.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "NPC/Shopkeeper.h"

// Player action animations (#21) and animal and shopkeeper motion (#22).

namespace AnimationTests
{
	struct FWorldScope
	{
		UWorld* World;
		FWorldScope()
		{
			UWorld::InitializationValues Values;
			Values.AllowAudioPlayback(false).CreatePhysicsScene(true).CreateNavigation(false).CreateAISystem(false);
			World = UWorld::CreateWorld(EWorldType::Game, false, NAME_None, nullptr, true, ERHIFeatureLevel::Num, &Values);
			GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
		}
		~FWorldScope()
		{
			World->DestroyWorld(false);
			GEngine->DestroyWorldContext(World);
		}
	};

	template <typename T>
	T* Spawn(UWorld* World)
	{
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		return World->SpawnActor<T>(T::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, Params);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FProceduralMotionTest, "AnimalFarm.Animation.ProceduralMotion",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FProceduralMotionTest::RunTest(const FString& Parameters)
{
	UProceduralMotionComponent* Motion = NewObject<UProceduralMotionComponent>();
	USceneComponent* Body = NewObject<USceneComponent>();
	Body->SetRelativeLocation(FVector(0.0f, 0.0f, 10.0f));
	Motion->SetTarget(Body);

	// Standing still: a small breathing bob and no waddle.
	float MaxRise = 0.0f;
	for (int32 Step = 0; Step < 300; ++Step)
	{
		Motion->StepMotion(1.0f / 60.0f, 0.0f);
		MaxRise = FMath::Max(MaxRise, static_cast<float>(Body->GetRelativeLocation().Z) - 10.0f);
		if (FMath::Abs(Body->GetRelativeRotation().Roll) > KINDA_SMALL_NUMBER) { AddError(TEXT("Idle should not roll")); break; }
	}
	TestTrue(TEXT("Idle breathing rises a little"), MaxRise > 0.1f && MaxRise <= Motion->BreathHeight + 0.01f);
	TestEqual(TEXT("Idle has no move blend"), Motion->GetMoveBlend(), 0.0f);

	// Walking: blends into hops as high as HopHeight, with a waddle.
	float MaxHop = 0.0f;
	float MaxRoll = 0.0f;
	for (int32 Step = 0; Step < 120; ++Step)
	{
		Motion->StepMotion(1.0f / 60.0f, 150.0f);
		MaxHop = FMath::Max(MaxHop, static_cast<float>(Body->GetRelativeLocation().Z) - 10.0f);
		MaxRoll = FMath::Max(MaxRoll, static_cast<float>(FMath::Abs(Body->GetRelativeRotation().Roll)));
	}
	TestEqual(TEXT("Fully blended into walking"), Motion->GetMoveBlend(), 1.0f);
	TestTrue(TEXT("Hops nearly as high as HopHeight"), MaxHop > Motion->HopHeight * 0.8f && MaxHop <= Motion->HopHeight + 0.01f);
	TestTrue(TEXT("Waddles side to side"), MaxRoll > 1.0f && MaxRoll <= Motion->WaddleDegrees + 0.01f);

	// Turned off: back to rest.
	Motion->bAnimate = false;
	Motion->StepMotion(1.0f / 60.0f, 150.0f);
	TestEqual(TEXT("Turned off returns to rest"), Body->GetRelativeLocation(), FVector(0.0f, 0.0f, 10.0f));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCharacterAnimationTest, "AnimalFarm.Animation.Characters",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCharacterAnimationTest::RunTest(const FString& Parameters)
{
	using namespace AnimationTests;
	FWorldScope Scope;

	// The player has an animation for every tool action, and E plays the reach.
	APlayerCharacter* Player = Spawn<APlayerCharacter>(Scope.World);
	if (!TestNotNull(TEXT("The player spawns"), Player)) return false;
	for (const EFarmToolAction Action : {EFarmToolAction::Clear, EFarmToolAction::Water, EFarmToolAction::Plant,
		EFarmToolAction::Feed, EFarmToolAction::Harvest, EFarmToolAction::PlaceAnimal})
	{
		const TObjectPtr<UAnimSequenceBase>* Animation = Player->ActionAnimations.Find(Action);
		TestTrue(FString::Printf(TEXT("Action %d has an animation"), static_cast<int32>(Action)), Animation && *Animation);
	}
	TestNotNull(TEXT("Interacting has an animation"), Player->InteractAnimation.Get());
	TestFalse(TEXT("Nothing to play is a no-op"), Player->PlayActionAnimation(nullptr));

	// The animal's placeholder body gets the procedural motion.
	AFarmAnimal* Sheep = Spawn<AFarmAnimal>(Scope.World);
	if (!TestNotNull(TEXT("The animal spawns"), Sheep)) return false;
	Sheep->SetStage(EAnimalStage::Adult);
	const UProceduralMotionComponent* Motion = Sheep->FindComponentByClass<UProceduralMotionComponent>();
	TestTrue(TEXT("The animal moves its placeholder body"), Motion && Motion->GetTarget()
		&& Motion->GetTarget()->GetFName() == TEXT("PlaceholderBody"));

	// The shopkeeper is the Farmer, looping his idle.
	AShopkeeper* Keeper = Spawn<AShopkeeper>(Scope.World);
	if (!TestNotNull(TEXT("The shopkeeper spawns"), Keeper)) return false;
	TestNotNull(TEXT("The shopkeeper has a mesh"), Keeper->GetMesh()->GetSkeletalMeshAsset());
	TestTrue(TEXT("The shopkeeper loops an idle"), Keeper->GetMesh()->AnimationData.AnimToPlay != nullptr
		&& Keeper->GetMesh()->AnimationData.bSavedLooping);
	TestNotNull(TEXT("The shopkeeper waves when greeted"), Keeper->GreetAnimation.Get());
	TestTrue(TEXT("The shopkeeper is the Farmer"), Keeper->GetMesh()->GetSkeletalMeshAsset() && Keeper->GetMesh()->GetSkeletalMeshAsset()->GetName() == TEXT("SK_Farmer"));

	// Pens tile whole fence panels along each side, with the gate side split around the gate.
	AAnimalPen* Pen = Spawn<AAnimalPen>(Scope.World);
	Pen->SetHalfSize(FVector2D(300.0, 300.0));
	TestEqual(TEXT("A 6 m pen has one panel a side, and one each side of the gate"), Pen->GetFencePanelCount(), 5);
	Pen->SetHalfSize(FVector2D(600.0, 300.0));
	TestEqual(TEXT("A 12 m side takes two panels"), Pen->GetFencePanelCount(), 7);
	Pen->Destroy();

	// An animal with a mesh and its own clips plays them instead of the procedural motion.
	USkeletalMesh* SheepMesh = LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/_Main/Character/Animals/Sheep/Sheep.Sheep"));
	UAnimSequenceBase* SheepIdle = LoadObject<UAnimSequenceBase>(nullptr, TEXT("/Game/_Main/Character/Animals/Sheep/SheepArmature_Idle.SheepArmature_Idle"));
	UAnimSequenceBase* SheepHop = LoadObject<UAnimSequenceBase>(nullptr, TEXT("/Game/_Main/Character/Animals/Sheep/SheepArmature_Jump.SheepArmature_Jump"));
	if (TestNotNull(TEXT("The sheep model is imported"), SheepMesh) && SheepIdle && SheepHop)
	{
		AFarmAnimal* Ewe = Spawn<AFarmAnimal>(Scope.World);
		Ewe->AdultMesh = SheepMesh;
		Ewe->IdleAnimation = SheepIdle;
		Ewe->MoveAnimation = SheepHop;
		Ewe->SetStage(EAnimalStage::Adult);
		TestTrue(TEXT("Standing still plays the idle"), Ewe->GetCurrentAnimation() == SheepIdle);
		Ewe->UpdateAnimation(100.0f);
		TestTrue(TEXT("Walking plays the hop"), Ewe->GetCurrentAnimation() == SheepHop);
		Ewe->UpdateAnimation(0.0f);
		TestTrue(TEXT("Stopping goes back to the idle"), Ewe->GetCurrentAnimation() == SheepIdle);
		const UProceduralMotionComponent* EweMotion = Ewe->FindComponentByClass<UProceduralMotionComponent>();
		TestTrue(TEXT("No procedural motion on an animated mesh"), EweMotion && !EweMotion->GetTarget());
		Ewe->Destroy();
	}

	// The sheep Blueprint uses the imported model and clips.
	UClass* SheepClass = LoadClass<AFarmAnimal>(nullptr, TEXT("/Game/_Main/Blueprints/Animals/BP_Sheep.BP_Sheep_C"));
	const AFarmAnimal* SheepDefaults = SheepClass ? GetDefault<AFarmAnimal>(SheepClass) : nullptr;
	TestTrue(TEXT("BP_Sheep has the sheep model and clips"), SheepDefaults && SheepDefaults->AdultMesh == SheepMesh
		&& SheepDefaults->IdleAnimation == SheepIdle && SheepDefaults->MoveAnimation == SheepHop);

	for (AActor* Actor : TArray<AActor*>{Keeper, Sheep, Player}) Actor->Destroy();
	return true;
}

// The player walks, runs and jumps with their feet keeping pace, in the shipped Blueprint too.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlayerLocomotionTest, "AnimalFarm.Animation.PlayerLocomotion",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FPlayerLocomotionTest::RunTest(const FString& Parameters)
{
	UClass* PlayerClass = LoadClass<APlayerCharacter>(nullptr, TEXT("/Game/_Main/Blueprints/BP_PlayerCharacter.BP_PlayerCharacter_C"));
	if (!TestNotNull(TEXT("BP_PlayerCharacter loads"), PlayerClass)) return false;
	const APlayerCharacter* Defaults = GetDefault<APlayerCharacter>(PlayerClass);
	const USkeletalMesh* Mesh = Defaults->GetMesh()->GetSkeletalMeshAsset();
	if (!TestNotNull(TEXT("The player has a mesh"), Mesh)) return false;
	TestEqual(TEXT("The player is the Farmer"), Mesh->GetName(), FString(TEXT("SK_Farmer")));
	TestTrue(TEXT("The player animates in code"), Defaults->GetMesh()->GetAnimClass() == UFarmerAnimInstance::StaticClass());

	// Every clip is made for the player's skeleton.
	TArray<const UAnimSequenceBase*> Clips{Defaults->IdleAnimation, Defaults->WalkAnimation, Defaults->RunAnimation,
		Defaults->FallAnimation, Defaults->InteractAnimation};
	for (const TPair<EFarmToolAction, TObjectPtr<UAnimSequenceBase>>& Pair : Defaults->ActionAnimations) Clips.Add(Pair.Value);
	TestEqual(TEXT("There is a clip for every action"), Defaults->ActionAnimations.Num(), 6);
	for (const UAnimSequenceBase* Clip : Clips)
	{
		if (!TestNotNull(TEXT("Every clip is set"), Clip)) return false;
		TestTrue(Clip->GetName() + TEXT(" is for the Farmer's skeleton"), Clip->GetSkeleton() == Mesh->GetSkeleton());
	}

	UFarmerAnimInstance* Anim = NewObject<UFarmerAnimInstance>(NewObject<USkeletalMeshComponent>());
	Anim->IdleAnimation = Defaults->IdleAnimation;
	Anim->WalkAnimation = Defaults->WalkAnimation;
	Anim->RunAnimation = Defaults->RunAnimation;
	Anim->FallAnimation = Defaults->FallAnimation;
	auto Step = [Anim](float Speed, bool bFalling)
	{
		for (int32 Frame = 0; Frame < 30; ++Frame) Anim->StepAnimation(1.0f / 30.0f, Speed, bFalling);
	};

	Step(150.0f, false);
	TestEqual(TEXT("A slow player moves"), Anim->GetMoveWeight(), 1.0f);
	TestEqual(TEXT("A slow player walks"), Anim->GetRunWeight(), 0.0f);
	TestEqual(TEXT("The walk keeps pace"), Anim->GetWalkPlayRate(), 150.0f / Anim->WalkStrideSpeed, 0.01f);

	const float FullSpeed = Defaults->GetCharacterMovement()->MaxWalkSpeed;
	Step(FullSpeed, false);
	TestEqual(TEXT("At full speed the player runs"), Anim->GetRunWeight(), 1.0f);
	TestEqual(TEXT("The run keeps pace"), Anim->GetRunPlayRate(), FullSpeed / Anim->RunStrideSpeed, 0.01f);

	Step(FullSpeed, true);
	TestEqual(TEXT("Jumping holds the airborne pose"), Anim->GetFallWeight(), 1.0f);
	Step(0.0f, false);
	TestEqual(TEXT("Landing drops it"), Anim->GetFallWeight(), 0.0f);
	TestEqual(TEXT("Stopping stands still"), Anim->GetMoveWeight(), 0.0f);
	return true;
}

#endif
