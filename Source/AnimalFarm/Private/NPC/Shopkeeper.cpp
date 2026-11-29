#include "NPC/Shopkeeper.h"

#include "Animals/FarmAnimal.h"
#include "Character/PlayerCharacter.h"
#include "Components/CapsuleComponent.h"
#include "Components/CurrencyComponent.h"
#include "Components/ShopComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Animation/AnimSequenceBase.h"
#include "Data/ItemCatalog.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

#define LOCTEXT_NAMESPACE "Shopkeeper"

namespace
{
	FShopkeeperLines MakeLines(std::initializer_list<FText> Texts)
	{
		FShopkeeperLines Result;
		Result.Lines.Append(Texts.begin(), Texts.size());
		return Result;
	}

	UStaticMeshComponent* MakePart(AActor* Owner, USceneComponent* Parent, const TCHAR* Name, UStaticMesh* Mesh,
		const FVector& Location, const FVector& Scale)
	{
		UStaticMeshComponent* Part = Owner->CreateDefaultSubobject<UStaticMeshComponent>(Name);
		Part->SetupAttachment(Parent);
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Part->SetGenerateOverlapEvents(false);
		Part->CanCharacterStepUpOn = ECB_No;
		if (Mesh) Part->SetStaticMesh(Mesh);
		Part->SetRelativeLocation(Location);
		Part->SetRelativeScale3D(Scale);
		return Part;
	}
}

AShopkeeper::AShopkeeper()
{
	PrimaryActorTick.bCanEverTick = false;
	AutoPossessAI = EAutoPossessAI::Disabled;
	AIControllerClass = nullptr;
	bUseControllerRotationYaw = false;
	GetCapsuleComponent()->InitCapsuleSize(40.0f, 90.0f);
	// Stays put: the player can bump into them without shoving them around.
	GetCharacterMovement()->bRunPhysicsWithNoController = true;
	GetCharacterMovement()->MaxWalkSpeed = 0.0f;

	Shop = CreateDefaultSubobject<UShopComponent>(TEXT("Shop"));
	static ConstructorHelpers::FObjectFinder<UItemCatalog> DefaultCatalog(TEXT("/Game/_Main/Data/Items/DA_ItemCatalog.DA_ItemCatalog"));
	if (DefaultCatalog.Succeeded()) Shop->Catalog = DefaultCatalog.Object;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	PlaceholderBody = MakePart(this, GetCapsuleComponent(), TEXT("PlaceholderBody"), Cylinder.Object,
		FVector(0.0f, 0.0f, -25.0f), FVector(0.7f, 0.7f, 1.3f));
	PlaceholderHead = MakePart(this, GetCapsuleComponent(), TEXT("PlaceholderHead"), Sphere.Object,
		FVector(0.0f, 0.0f, 65.0f), FVector(0.5f));

	// The shopkeeper (#22): the cubic low-poly Farmer from Fab ("Animated Farmer" by
	// Ursa.Animation, Fab Standard License) in his hat, idling behind the counter and waving when
	// greeted. The placeholder shapes hide when this mesh is set.
	static ConstructorHelpers::FObjectFinder<USkeletalMesh> FarmerMesh(TEXT("/Game/_Main/Character/Farmer/SKM_Farmer_male.SKM_Farmer_male"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> HatMesh(TEXT("/Game/_Main/Character/Farmer/SM_Hat.SM_Hat"));
	static ConstructorHelpers::FObjectFinder<UAnimSequenceBase> IdleAnim(TEXT("/Game/_Main/Character/Farmer/Animations/anim_Farmer_idle_basic_01.anim_Farmer_idle_basic_01"));
	static ConstructorHelpers::FObjectFinder<UAnimSequenceBase> NodAnim(TEXT("/Game/_Main/Character/Farmer/Animations/anim_Farmer_waving_R_hand.anim_Farmer_waving_R_hand"));
	if (FarmerMesh.Succeeded())
	{
		GetMesh()->SetSkeletalMeshAsset(FarmerMesh.Object);
		GetMesh()->SetRelativeLocationAndRotation(FVector(0.0f, 0.0f, -90.0f), FRotator(0.0f, -90.0f, 0.0f));
	}
	Hat = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Hat"));
	Hat->SetupAttachment(GetMesh(), TEXT("unrealhat_m"));
	// The hat bone's X axis points up out of the head; the hat mesh is modelled Z-up.
	Hat->SetRelativeRotation(FRotator(-90.0f, 0.0f, 0.0f));
	Hat->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Hat->SetGenerateOverlapEvents(false);
	if (HatMesh.Succeeded()) Hat->SetStaticMesh(HatMesh.Object);
	if (IdleAnim.Succeeded())
	{
		IdleAnimation = IdleAnim.Object;
		GetMesh()->SetAnimationMode(EAnimationMode::AnimationSingleNode);
		GetMesh()->AnimationData.AnimToPlay = IdleAnim.Object;
		GetMesh()->AnimationData.bSavedLooping = true;
		GetMesh()->AnimationData.bSavedPlaying = true;
	}
	if (NodAnim.Succeeded()) GreetAnimation = NodAnim.Object;

	ShopkeeperName = LOCTEXT("Name", "General Store");

	Lines.Add(EShopkeeperMood::Broke, MakeLines({
		LOCTEXT("Broke1", "Bit tight this week? Wheat seeds are cheap, and they grow fast."),
		LOCTEXT("Broke2", "Everyone starts with empty pockets. Sell a harvest and come back."),
		LOCTEXT("Broke3", "No coin, no problem. I'll be here when the crops come in.")}));
	Lines.Add(EShopkeeperMood::NewFarm, MakeLines({
		LOCTEXT("New1", "A fresh farm! A sheep crate would liven the place up."),
		LOCTEXT("New2", "Clear a bit of land, plant some seeds, and you're on your way."),
		LOCTEXT("New3", "Welcome! Seeds on the left, crates on the right.")}));
	Lines.Add(EShopkeeperMood::ProductsReady, MakeLines({
		LOCTEXT("Product1", "Your animals have something for you. I'll buy whatever they give."),
		LOCTEXT("Product2", "Is that wool I see waiting? Bring it here before it piles up."),
		LOCTEXT("Product3", "Collect from your grown animals and I'll pay a fair price.")}));
	Lines.Add(EShopkeeperMood::HungryAnimals, MakeLines({
		LOCTEXT("Hungry1", "Your animals look peckish. A bit of wheat goes a long way."),
		LOCTEXT("Hungry2", "Fed animals grow. Hungry ones just look at you."),
		LOCTEXT("Hungry3", "Don't forget the animals' supper today.")}));
	Lines.Add(EShopkeeperMood::Thriving, MakeLines({
		LOCTEXT("Thriving1", "Look at you! Best farm in the valley."),
		LOCTEXT("Thriving2", "With money like that, how about a new barn?"),
		LOCTEXT("Thriving3", "Business is booming. For both of us!")}));
	Lines.Add(EShopkeeperMood::Growing, MakeLines({
		LOCTEXT("Growing1", "The farm's coming along nicely."),
		LOCTEXT("Growing2", "Good to see you. What'll it be today?"),
		LOCTEXT("Growing3", "Steady work makes a fine farm.")}));
}

void AShopkeeper::BeginPlay()
{
	Super::BeginPlay();
	const bool bHasMesh = GetMesh() && GetMesh()->GetSkeletalMeshAsset() != nullptr;
	PlaceholderBody->SetVisibility(!bHasMesh);
	PlaceholderHead->SetVisibility(!bHasMesh);
}

void AShopkeeper::Interact(AActor* Interactor, UPrimitiveComponent* HitComponent)
{
	Greet(Cast<APlayerCharacter>(Interactor));
}

FFarmSnapshot AShopkeeper::TakeSnapshot(const APlayerCharacter* Player) const
{
	FFarmSnapshot Farm;
	if (Player && Player->CurrencyComponent) Farm.Money = Player->CurrencyComponent->GetMoney();
	if (UWorld* World = GetWorld())
	{
		for (TActorIterator<AFarmAnimal> It(World); It; ++It)
		{
			++Farm.Animals;
			if (It->GetStage() == EAnimalStage::Adult) ++Farm.AdultAnimals;
			if (!It->IsFedToday()) ++Farm.HungryAnimals;
			if (It->HasProductReady()) ++Farm.ProductsReady;
		}
	}
	return Farm;
}

EShopkeeperMood AShopkeeper::MoodFor(const FFarmSnapshot& Farm) const
{
	if (Farm.Money < BrokeBelow) return EShopkeeperMood::Broke;
	if (Farm.Animals == 0) return EShopkeeperMood::NewFarm;
	if (Farm.ProductsReady > 0) return EShopkeeperMood::ProductsReady;
	if (Farm.HungryAnimals > 0) return EShopkeeperMood::HungryAnimals;
	if (Farm.Money >= ThrivingAt && Farm.AdultAnimals > 0) return EShopkeeperMood::Thriving;
	return EShopkeeperMood::Growing;
}

FText AShopkeeper::PickLine(const FFarmSnapshot& Farm)
{
	const FShopkeeperLines* Pool = Lines.Find(MoodFor(Farm));
	if (!Pool || Pool->Lines.IsEmpty()) Pool = Lines.Find(EShopkeeperMood::Growing);
	if (!Pool || Pool->Lines.IsEmpty()) return FText::GetEmpty();

	if (!bStreamSeeded)
	{
		LineStream.Initialize(LineSeed != 0 ? LineSeed : FMath::Rand());
		bStreamSeeded = true;
	}

	const int32 Count = Pool->Lines.Num();
	int32 Pick = LineStream.RandRange(0, Count - 1);
	// Never the same line twice running: step to the next one instead.
	if (Count > 1 && Pool->Lines[Pick].EqualTo(LastLine)) Pick = (Pick + 1) % Count;
	LastLine = Pool->Lines[Pick];
	return LastLine;
}

void AShopkeeper::Greet(APlayerCharacter* Player)
{
	if (!Player) return;
	const FVector ToPlayer = Player->GetActorLocation() - GetActorLocation();
	if (!ToPlayer.IsNearlyZero()) SetActorRotation(FRotator(0.0f, ToPlayer.Rotation().Yaw, 0.0f));

	Shop->ShopTitle = ShopkeeperName;
	Shop->Greeting = PickLine(TakeSnapshot(Player));
	PlayGreeting();
	Player->OpenShop(Shop);
}

void AShopkeeper::PlayGreeting()
{
	USkeletalMeshComponent* Body = GetMesh();
	if (!Body || !GreetAnimation || !Body->GetSkeletalMeshAsset()) return;
	Body->PlayAnimation(GreetAnimation, false);
	if (UWorld* World = GetWorld())
	{
		// Back to the idle once the nod is done.
		World->GetTimerManager().SetTimer(GreetTimer, FTimerDelegate::CreateWeakLambda(this, [this]()
		{
			if (IdleAnimation && GetMesh()) GetMesh()->PlayAnimation(IdleAnimation, true);
		}), FMath::Max(GreetAnimation->GetPlayLength(), 0.1f), false);
	}
}

#undef LOCTEXT_NAMESPACE
