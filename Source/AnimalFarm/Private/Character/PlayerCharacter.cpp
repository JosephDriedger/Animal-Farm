// Fill out your copyright notice in the Description page of Project Settings.


#include "Character/PlayerCharacter.h"

#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputActionValue.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Character/FarmTargeting.h"
#include "Character/FarmerAnimInstance.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/OverlapResult.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Input/FarmInputConfig.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"
#include "Animals/AnimalPen.h"
#include "Animals/FarmAnimal.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimSequenceBase.h"
#include "Components/SkeletalMeshComponent.h"
#include "Audio/FarmAudioSubsystem.h"
#include "Camera/CameraComponent.h"
#include "Components/BuildModeComponent.h"
#include "Components/CurrencyComponent.h"
#include "Components/FarmMilestonesComponent.h"
#include "Components/FarmOrdersComponent.h"
#include "Components/FarmProgressComponent.h"
#include "Components/FirstDayGuideComponent.h"
#include "Components/InventoryComponent.h"
#include "Components/ShopComponent.h"
#include "Components/StorageComponent.h"
#include "Core/FarmMenuSubsystem.h"
#include "Engine/LocalPlayer.h"
#include "Blueprint/GameViewportSubsystem.h"
#include "Data/ItemCatalog.h"
#include "Data/ItemDataAsset.h"
#include "GameFramework/SpringArmComponent.h"
#include "Interactable/Interactable.h"
#include "Interactable/ItemPickup.h"
#include "Kismet/GameplayStatics.h"
#include "Placement/FarmPlacement.h"
#include "Placement/GridPlacement.h"
#include "TimerManager.h"
#include "Tilemap/TileGrid.h"
#include "UI/BuildModeWidget.h"
#include "UI/FarmPanelWidget.h"
#include "UI/InventoryWidget.h"
#include "UI/FarmJournalWidget.h"
#include "UI/OrderBoardWidget.h"
#include "UI/ShopWidget.h"
#include "UI/StorageWidget.h"
#include "VFX/FarmEffectsSubsystem.h"


// Sets default values
APlayerCharacter::APlayerCharacter()
{
	// Set this character to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

	// Top-down movement (#9): the character turns to face where it walks, not where the
	// camera looks, and the camera never turns with the mouse.
	bUseControllerRotationYaw = false;
	bUseControllerRotationPitch = false;
	bUseControllerRotationRoll = false;
	if (UCharacterMovementComponent* Movement = GetCharacterMovement())
	{
		Movement->bOrientRotationToMovement = true;
		Movement->RotationRate = FRotator(0.0f, 720.0f, 0.0f);
	}

	// Follow camera (#13). The arm holds a fixed angle in world space and sits at the
	// (optionally clamped) focus point each tick, so it neither spins with the character nor
	// leaves the farm bounds.
	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->SetUsingAbsoluteRotation(true);
	CameraBoom->bUsePawnControlRotation = false;
	CameraBoom->bInheritPitch = false;
	CameraBoom->bInheritYaw = false;
	CameraBoom->bInheritRoll = false;
	// Walls and buildings between the camera and the player should not yank it in close.
	CameraBoom->bDoCollisionTest = false;
	CameraBoom->bEnableCameraLag = true;
	CameraBoom->CameraLagSpeed = 8.0f;
	CameraBoom->TargetArmLength = DefaultZoom;
	CameraBoom->SetRelativeRotation(FRotator(-CameraPitch, CameraYaw, 0.0f));

	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;

	// The interaction highlight: a flat square laid under the target.
	TargetMarker = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("TargetMarker"));
	TargetMarker->SetupAttachment(RootComponent);
	TargetMarker->SetUsingAbsoluteLocation(true);
	TargetMarker->SetUsingAbsoluteRotation(true);
	TargetMarker->SetUsingAbsoluteScale(true);
	TargetMarker->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	TargetMarker->SetCastShadow(false);
	TargetMarker->SetVisibility(false);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> MarkerMesh(TEXT("/Engine/BasicShapes/Plane.Plane"));
	if (MarkerMesh.Succeeded()) TargetMarker->SetStaticMesh(MarkerMesh.Object);
	TargetMarker->SetMaterial(0, TargetMaterial);
	
	// Plot Start Marker
	PlotStartMarker = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PlotStartMarker"));
	PlotStartMarker->SetupAttachment(RootComponent);
	PlotStartMarker->SetUsingAbsoluteLocation(true);
	PlotStartMarker->SetUsingAbsoluteRotation(true);
	PlotStartMarker->SetUsingAbsoluteScale(true);
	PlotStartMarker->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	PlotStartMarker->SetCastShadow(false);
	PlotStartMarker->SetVisibility(false);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> PlotStartMesh(TEXT("/Engine/BasicShapes/Plane.Plane"));
	if (PlotStartMesh.Succeeded()) PlotStartMarker->SetStaticMesh(PlotStartMesh.Object);
	PlotStartMarker->SetMaterial(0, PlotStartMaterial);
	
	// Plot Start Marker
	PlotEndMarker = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PlotEndMarker"));
	PlotEndMarker->SetupAttachment(RootComponent);
	PlotEndMarker->SetUsingAbsoluteLocation(true);
	PlotEndMarker->SetUsingAbsoluteRotation(true);
	PlotEndMarker->SetUsingAbsoluteScale(true);
	PlotEndMarker->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	PlotEndMarker->SetCastShadow(false);
	PlotEndMarker->SetVisibility(false);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> PlotEndMesh(TEXT("/Engine/BasicShapes/Plane.Plane"));
	if (PlotStartMesh.Succeeded()) PlotEndMarker->SetStaticMesh(PlotEndMesh.Object);
	PlotEndMarker->SetMaterial(0, PlotEndMaterial);

	BuildPreview = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BuildPreview"));
	BuildPreview->SetupAttachment(RootComponent);
	BuildPreview->SetUsingAbsoluteLocation(true);
	BuildPreview->SetUsingAbsoluteRotation(true);
	BuildPreview->SetUsingAbsoluteScale(true);
	BuildPreview->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	BuildPreview->SetCastShadow(false);
	BuildPreview->SetVisibility(false);
	if (PlotStartMesh.Succeeded()) BuildPreview->SetStaticMesh(PlotStartMesh.Object);

	InventoryComponent = CreateDefaultSubobject<UInventoryComponent>(TEXT("InventoryComponent"));
	// The hotbar row plus two full rows of bag.
	InventoryComponent->SetCapacity(UInventoryComponent::HotbarSize * 3);
	CurrencyComponent = CreateDefaultSubobject<UCurrencyComponent>(TEXT("CurrencyComponent"));
	BuildModeComponent = CreateDefaultSubobject<UBuildModeComponent>(TEXT("BuildModeComponent"));
	GuideComponent = CreateDefaultSubobject<UFirstDayGuideComponent>(TEXT("GuideComponent"));
	ProgressComponent = CreateDefaultSubobject<UFarmProgressComponent>(TEXT("ProgressComponent"));
	OrdersComponent = CreateDefaultSubobject<UFarmOrdersComponent>(TEXT("OrdersComponent"));
	MilestonesComponent = CreateDefaultSubobject<UFarmMilestonesComponent>(TEXT("MilestonesComponent"));

	// The player is the Farmer from Quaternius' Ultimate Modular Men pack (CC0), hat included.
	// His own pack covers moving and using things; planting, watering and picking come from
	// Quaternius' Universal Animation Library 2 (CC0). See docs/animations.md.
	static ConstructorHelpers::FObjectFinder<USkeletalMesh> FarmerMesh(TEXT("/Game/_Main/Character/ModularMen/SK_Farmer.SK_Farmer"));
	if (FarmerMesh.Succeeded())
	{
		GetMesh()->SetSkeletalMeshAsset(FarmerMesh.Object);
		GetMesh()->SetRelativeLocationAndRotation(FVector(0.0f, 0.0f, -88.0f), FRotator(0.0f, -90.0f, 0.0f));
	}
	GetMesh()->SetAnimInstanceClass(UFarmerAnimInstance::StaticClass());

	auto Clip = [](const TCHAR* Name) -> UAnimSequenceBase*
	{
		const FString Path = FString::Printf(TEXT("/Game/_Main/Character/ModularMen/Animations/%s.%s"), Name, Name);
		return LoadObject<UAnimSequenceBase>(nullptr, *Path);
	};
	IdleAnimation = Clip(TEXT("Anim_Idle"));
	WalkAnimation = Clip(TEXT("Anim_Walk"));
	RunAnimation = Clip(TEXT("Anim_Run"));
	FallAnimation = Clip(TEXT("Anim_Fall"));
	if (UAnimSequenceBase* Hoe = Clip(TEXT("Anim_Hoe"))) ActionAnimations.Add(EFarmToolAction::Clear, Hoe);
	if (UAnimSequenceBase* Water = Clip(TEXT("Anim_Watering"))) ActionAnimations.Add(EFarmToolAction::Water, Water);
	if (UAnimSequenceBase* Plant = Clip(TEXT("Anim_PlantSeed"))) ActionAnimations.Add(EFarmToolAction::Plant, Plant);
	if (UAnimSequenceBase* Harvest = Clip(TEXT("Anim_Harvest")))
	{
		// Picking a crop and setting a crate down both reach to the ground.
		ActionAnimations.Add(EFarmToolAction::Harvest, Harvest);
		ActionAnimations.Add(EFarmToolAction::PlaceAnimal, Harvest);
	}
	if (UAnimSequenceBase* Interact = Clip(TEXT("Anim_Interact")))
	{
		// Feeding and using things (storage, the shop) reach out in front.
		ActionAnimations.Add(EFarmToolAction::Feed, Interact);
		InteractAnimation = Interact;
	}

	static ConstructorHelpers::FObjectFinder<UItemCatalog> DefaultCatalog(TEXT("/Game/_Main/Data/Items/DA_ItemCatalog.DA_ItemCatalog"));
	if (DefaultCatalog.Succeeded()) ItemCatalog = DefaultCatalog.Object;
}

bool APlayerCharacter::PlayActionAnimation(UAnimSequenceBase* Animation)
{
	UAnimInstance* Anim = Animation && GetMesh() ? GetMesh()->GetAnimInstance() : nullptr;
	if (!Anim) return false;
	const float Rate = FMath::Max(ActionAnimationRate, 0.1f);
	if (UFarmerAnimInstance* FarmerAnim = Cast<UFarmerAnimInstance>(Anim)) FarmerAnim->PlayAction(Animation, Rate);
	// A Blueprint with an animation Blueprint of its own: play it on that Blueprint's slot.
	else if (!Anim->PlaySlotAnimationAsDynamicMontage(Animation, ActionSlot, 0.1f, 0.15f, Rate)) return false;

	// Stand still for the action so the feet don't slide under a full-body animation.
	if (bHoldStillDuringAction && GetCharacterMovement() && GetWorld())
	{
		GetCharacterMovement()->StopMovementImmediately();
		bActionInProgress = true;
		const float Duration = FMath::Max(Animation->GetPlayLength() / Rate - 0.15f, 0.05f);
		GetWorld()->GetTimerManager().SetTimer(ActionTimer, FTimerDelegate::CreateWeakLambda(this, [this]()
		{
			bActionInProgress = false;
		}), Duration, false);
	}
	return true;
}

void APlayerCharacter::CreateField(FIntPoint Start, FIntPoint End)
{
	if (!Grid) return;
	if (Grid->CreatePlot(Start, End, Field)) UFirstDayGuideComponent::Report(this, EGuideStep::PlacePlot);
}

// Called to bind functionality to input
void APlayerCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
	// F1 and F10 stay plain key bindings: they are keyboard-only skip and settings keys.
	PlayerInputComponent->BindKey(EKeys::F1, IE_Pressed, this, &APlayerCharacter::SkipGuide);
	PlayerInputComponent->BindKey(EKeys::F10, IE_Pressed, this, &APlayerCharacter::ToggleSettings);
	PlayerInputComponent->BindKey(EKeys::J, IE_Pressed, this, &APlayerCharacter::ToggleJournal);

	if (!FarmInput) FarmInput = UFarmInputConfig::Create(this);

	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem =
			ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()))
		{
			Subsystem->RemoveMappingContext(FarmInput->Context);
			Subsystem->AddMappingContext(FarmInput->Context, UFarmInputConfig::Priority);
		}
	}

	UEnhancedInputComponent* Input = Cast<UEnhancedInputComponent>(PlayerInputComponent);
	if (!Input) return;

	Input->BindAction(FarmInput->Move, ETriggerEvent::Triggered, this, &APlayerCharacter::Move);
	Input->BindAction(FarmInput->Zoom, ETriggerEvent::Triggered, this, &APlayerCharacter::Zoom);
	Input->BindAction(FarmInput->Interact, ETriggerEvent::Started, this, &APlayerCharacter::Interact);
	Input->BindAction(FarmInput->UseTool, ETriggerEvent::Started, this, &APlayerCharacter::OnUseTool);
	Input->BindAction(FarmInput->Inventory, ETriggerEvent::Started, this, &APlayerCharacter::ToggleInventory);
	Input->BindAction(FarmInput->DropItem, ETriggerEvent::Started, this, &APlayerCharacter::DropHeldItem);
	Input->BindAction(FarmInput->BuildMode, ETriggerEvent::Started, this, &APlayerCharacter::ToggleBuildMode);
	// An open panel handles Esc itself while it has focus.
	Input->BindAction(FarmInput->Pause, ETriggerEvent::Started, this, &APlayerCharacter::TogglePauseMenu);
	
	Input->BindAction(FarmInput->PlotStart, ETriggerEvent::Started, this, &APlayerCharacter::SetPlotStart);
	Input->BindAction(FarmInput->PlotEnd, ETriggerEvent::Started, this, &APlayerCharacter::SetPlotEnd);

	// Hotbar: the number keys pick a slot, the mouse wheel (or the shoulders) steps through the
	// filled ones.
	Input->BindAction(FarmInput->HotbarNext, ETriggerEvent::Started, this, &APlayerCharacter::HotbarNext);
	Input->BindAction(FarmInput->HotbarPrevious, ETriggerEvent::Started, this, &APlayerCharacter::HotbarPrevious);
	Input->BindAction(FarmInput->HotbarScroll, ETriggerEvent::Triggered, this, &APlayerCharacter::HotbarScroll);
	for (int32 Index = 0; Index < FarmInput->HotbarSlots.Num(); ++Index)
	{
		Input->BindActionValueLambda(FarmInput->HotbarSlots[Index], ETriggerEvent::Started,
			[this, Index](const FInputActionValue&) { SelectHotbarSlot(Index); });
	}
}

void APlayerCharacter::SelectHotbarSlot(int32 Index)
{
	if (InventoryComponent && InventoryComponent->SelectHotbarSlot(Index)) UFarmAudioSubsystem::Play(this, EFarmSound::UIClick);
}

void APlayerCharacter::HotbarNext()
{
	if (InventoryComponent && InventoryComponent->CycleHotbar(1)) UFarmAudioSubsystem::Play(this, EFarmSound::UIClick);
}

void APlayerCharacter::HotbarPrevious()
{
	if (InventoryComponent && InventoryComponent->CycleHotbar(-1)) UFarmAudioSubsystem::Play(this, EFarmSound::UIClick);
}

void APlayerCharacter::ScrollHotbar(float Notches)
{
	// Turning the other way drops what was left over from the first direction.
	if (Notches * HotbarScrollRemainder < 0.0f) HotbarScrollRemainder = 0.0f;
	HotbarScrollRemainder += Notches;
	// Allow for float error, so ten tenths of a notch still make one.
	constexpr float Whole = 1.0f - UE_KINDA_SMALL_NUMBER;
	while (HotbarScrollRemainder >= Whole)
	{
		HotbarScrollRemainder -= 1.0f;
		HotbarPrevious();
	}
	while (HotbarScrollRemainder <= -Whole)
	{
		HotbarScrollRemainder += 1.0f;
		HotbarNext();
	}
}

void APlayerCharacter::HotbarScroll(const FInputActionValue& Value)
{
	ScrollHotbar(Value.Get<float>());
}

// Called when the game starts or when spawned
void APlayerCharacter::BeginPlay()
{
	Super::BeginPlay();

	if (!Grid)
	{
		Grid = Cast<ATileGrid>(UGameplayStatics::GetActorOfClass(GetWorld(), ATileGrid::StaticClass()));
	}
	if (!Grid)
	{
		UE_LOG(LogTemp, Warning, TEXT("PlayerCharacter: no TileGrid found in the level"));
	}

	ApplyCameraSettings();

	// The title screen waits a tick so the controller has finished possessing the pawn
	// before the menu asks for focus.
	if (bShowMainMenuOnStart)
	{
		GetWorldTimerManager().SetTimerForNextTick(this, &APlayerCharacter::ShowMainMenu);
	}
	
	// Markers with no material set in the Blueprint get a bright colour, so they stand out
	// from the grass instead of showing the plain grey default.
	auto ApplyMarkerMaterial = [this](UStaticMeshComponent* Marker, UMaterialInterface* Material, const FLinearColor& Fallback)
	{
		if (!Marker) return;
		if (Material)
		{
			Marker->SetMaterial(0, Material);
			return;
		}
		UMaterialInterface* Basic = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
		if (UMaterialInstanceDynamic* Tinted = Basic ? UMaterialInstanceDynamic::Create(Basic, this) : nullptr)
		{
			Tinted->SetVectorParameterValue(TEXT("Color"), Fallback);
			Marker->SetMaterial(0, Tinted);
		}
	};
	ApplyMarkerMaterial(TargetMarker, TargetMaterial, FLinearColor(1.0f, 0.85f, 0.1f));
	ApplyMarkerMaterial(PlotStartMarker, PlotStartMaterial, FLinearColor(0.15f, 0.55f, 1.0f));
	ApplyMarkerMaterial(PlotEndMarker, PlotEndMaterial, FLinearColor(1.0f, 0.35f, 0.15f));

	if (UMaterialInterface* Basic = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial")))
	{
		BuildPreviewMaterial = UMaterialInstanceDynamic::Create(Basic, this);
		if (BuildPreview) BuildPreview->SetMaterial(0, BuildPreviewMaterial);
	}

	// Build mode places through whatever placement system the level has; on the real farm
	// that is the tile grid.
	if (Grid && !FarmPlacement::Find(GetWorld()))
	{
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		if (AGridPlacement* Placement = GetWorld()->SpawnActor<AGridPlacement>(Params)) Placement->Grid = Grid;
	}
	if (BuildModeComponent) BuildModeComponent->OnConfirmed.AddUniqueDynamic(this, &APlayerCharacter::OnBuildConfirmed);
}

void APlayerCharacter::UpdateBuildPreview()
{
	IFarmPlacement* Placement = FarmPlacement::Find(GetWorld());
	if (!BuildModeComponent || !Placement || BuildModeComponent->GetState() != EBuildModeState::Placing)
	{
		if (BuildPreview) BuildPreview->SetVisibility(false);
		BuildPreviewValid = -1;
		BuildPreviewOption = NAME_None;
		return;
	}

	const FBuildOption Option = BuildModeComponent->GetSelectedOption();
	const float Cell = Placement->GetCellSize();
	const bool bCarrying = BuildModeComponent->IsCarrying();
	const bool bPicking = Option.Tool != EBuildTool::Build && !bCarrying;
	FIntPoint Size = BuildModeComponent->GetSize();
	FIntPoint Origin;
	FText Reason;
	bool bValid = false;
	if (bPicking)
	{
		// Move and Remove act on the tile just in front of the player; the preview covers
		// whatever stands there.
		const FIntPoint Target = Placement->WorldToCell(GetActorLocation() + GetActorForwardVector() * Cell * 1.25f);
		FName PlacedID;
		if (Placement->FindPlaced(Target, PlacedID, Origin, Size))
		{
			bValid = Option.Tool == EBuildTool::Remove ? Placement->CanRemoveAt(Target, Reason) : true;
		}
		else
		{
			Origin = Target;
			Size = FIntPoint(1, 1);
			Reason = Option.Tool == EBuildTool::Remove
				? NSLOCTEXT("Build", "AimRemove", "Face something you built to remove it")
				: NSLOCTEXT("Build", "AimMove", "Face something you built to pick it up");
		}
		BuildTargetCell = Target;
	}
	else
	{
		// Aim just past the player, far enough that a big footprint doesn't sit on top of them.
		const float Reach = FMath::Max(Size.X, Size.Y) * Cell * 0.5f + Cell * 0.75f;
		const FVector Aim = GetActorLocation() + GetActorForwardVector() * Reach;
		Origin = FarmPlacement::OriginFor(*Placement, Aim, Size);
	}

	// Whether the materials are there can change while standing still (picking some up).
	FText CostReason;
	const bool bAffordable = BuildModeComponent->CanAfford(Option, Size, CostReason);
	const bool bAffordChanged = bAffordable != bBuildAffordable;
	bBuildAffordable = bAffordable;

	// Build mode forgets the verdict whenever the size changes, so check again then too. The
	// tools check every frame (what they face can change under them) but only report changes.
	const bool bMoved = bPicking || bAffordChanged || Origin != BuildOrigin || Size != BuildPreviewSize || Option.ID != BuildPreviewOption
		|| (BuildPreviewValid == 1 && !BuildModeComponent->IsPlacementValid());
	if (bMoved)
	{
		if (!bPicking)
		{
			bValid = bCarrying ? Placement->CanMove(BuildModeComponent->GetCarryFrom(), Origin, Reason)
				: Placement->CanPlace(Option, Origin, Size, Reason);
			// A good spot still needs the materials to build it.
			if (bValid && !bAffordable)
			{
				bValid = false;
				Reason = CostReason;
			}
		}
		const bool bChanged = Origin != BuildOrigin || Size != BuildPreviewSize || Option.ID != BuildPreviewOption
			|| BuildPreviewValid != (bValid ? 1 : 0) || bValid != BuildModeComponent->IsPlacementValid()
			|| !Reason.EqualTo(BuildModeComponent->GetInvalidReason());
		BuildOrigin = Origin;
		BuildPreviewSize = Size;
		BuildPreviewOption = Option.ID;
		BuildPreviewValid = bValid ? 1 : 0;
		if (bChanged)
		{
			BuildModeComponent->SetPlacementValidity(bValid, Reason);
			if (BuildPreviewMaterial)
			{
				// Green to place, amber to take down, red when it can't be done.
				const FLinearColor Good = Option.Tool == EBuildTool::Remove ? FLinearColor(1.0f, 0.55f, 0.1f) : FLinearColor(0.2f, 0.85f, 0.25f);
				BuildPreviewMaterial->SetVectorParameterValue(TEXT("Color"), bValid ? Good : FLinearColor(0.9f, 0.15f, 0.1f));
			}
		}
	}

	if (BuildPreview)
	{
		FVector Centre = FarmPlacement::FootprintCentre(*Placement, Origin, Size);
		Centre.Z += 5.0f;
		BuildPreview->SetWorldLocation(Centre);
		// The engine plane is 100 units square.
		BuildPreview->SetWorldScale3D(FVector(Size.X * Cell / 100.0f, Size.Y * Cell / 100.0f, 1.0f));
		BuildPreview->SetVisibility(true);
	}
}

void APlayerCharacter::OnBuildConfirmed(const FBuildOption& Option, FIntPoint Size)
{
	IFarmPlacement* Placement = FarmPlacement::Find(GetWorld());
	if (!Placement || BuildOrigin == FIntPoint::NoneValue) return;
	switch (Option.Tool)
	{
	case EBuildTool::Build:
		if (Placement->Place(Option, BuildOrigin, Size) && BuildModeComponent) BuildModeComponent->Pay(Option, Size);
		break;
	case EBuildTool::Remove:
	{
		// Taking something down gives back what it cost; what doesn't fit lands at the player's feet.
		FName PlacedID;
		FIntPoint PlacedOrigin, PlacedSize;
		const bool bFound = Placement->FindPlaced(BuildTargetCell, PlacedID, PlacedOrigin, PlacedSize);
		if (Placement->RemoveAt(BuildTargetCell) && bFound && BuildModeComponent)
		{
			DropBuildMaterials(BuildModeComponent->Refund(PlacedID, PlacedSize));
		}
		break;
	}
	case EBuildTool::Move:
		if (BuildModeComponent && BuildModeComponent->IsCarrying())
		{
			Placement->Move(BuildModeComponent->GetCarryFrom(), BuildOrigin);
		}
		else if (BuildModeComponent)
		{
			// Pick up what the Move tool faces; the preview carries it from now on.
			FName PlacedID;
			FIntPoint Origin, PlacedSize;
			if (Placement->FindPlaced(BuildTargetCell, PlacedID, Origin, PlacedSize))
			{
				BuildModeComponent->StartCarrying(BuildModeComponent->FindOption(PlacedID), PlacedSize, Origin);
			}
		}
		break;
	}
	BuildPreviewValid = -1;
	BuildPreviewOption = NAME_None;
}

void APlayerCharacter::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	ClosePanel();
	SetHighlight(nullptr);
	Super::EndPlay(EndPlayReason);
}

// Called every frame
void APlayerCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	CameraBoom->TargetArmLength = FMath::FInterpTo(CameraBoom->TargetArmLength, TargetZoom, DeltaTime, 10.0f);
	CameraBoom->SetWorldLocation(CameraFocusFor(GetActorLocation()));

	if (IsLocallyControlled())
	{
		RefreshInteractTarget();
		UpdateBuildPreview();
	}
}

// --- Camera -------------------------------------------------------------------------------

void APlayerCharacter::ApplyCameraSettings()
{
	// Set from the properties at runtime as well as in the constructor, so tuning them on
	// BP_PlayerCharacter or a placed player takes effect.
	MaxZoom = FMath::Max(MaxZoom, MinZoom);
	TargetZoom = FMath::Clamp(DefaultZoom, MinZoom, MaxZoom);
	CameraBoom->TargetArmLength = TargetZoom;
	CameraBoom->SetUsingAbsoluteLocation(true);
	CameraBoom->SetWorldRotation(FRotator(-CameraPitch, CameraYaw, 0.0f));
	CameraBoom->SetWorldLocation(CameraFocusFor(GetActorLocation()));
}

void APlayerCharacter::ZoomCamera(float Notches)
{
	TargetZoom = FMath::Clamp(TargetZoom - Notches * ZoomStep, MinZoom, FMath::Max(MaxZoom, MinZoom));
}

void APlayerCharacter::Zoom(const FInputActionValue& Value)
{
	// Ctrl and the wheel send whole notches; the stick sends a held value every frame, so scale it
	// down to a steady rate.
	const float Amount = Value.Get<float>();
	ZoomCamera(FMath::Abs(Amount) >= 1.0f ? Amount : Amount * 0.1f);
}

FVector APlayerCharacter::CameraFocusFor(const FVector& PlayerLocation) const
{
	if (!bClampCameraToBounds || !CameraBounds.bIsValid) return PlayerLocation;
	return FVector(
		FMath::Clamp(PlayerLocation.X, CameraBounds.Min.X, CameraBounds.Max.X),
		FMath::Clamp(PlayerLocation.Y, CameraBounds.Min.Y, CameraBounds.Max.Y),
		PlayerLocation.Z);
}

// --- Movement -----------------------------------------------------------------------------

void APlayerCharacter::Move(const FInputActionValue& Value)
{
	if (!GetController() || bActionInProgress) return;
	const FVector Direction = FarmTargeting::MoveDirection(Value.Get<FVector2D>(), CameraYaw);
	AddMovementInput(Direction, Direction.Size());
}

// --- Interaction --------------------------------------------------------------------------

void APlayerCharacter::RefreshInteractTarget()
{
	UWorld* World = GetWorld();
	if (!World) return;

	const FVector Origin = GetActorLocation();
	const FVector Forward = GetActorForwardVector();

	// Everything near the spot just in front of the player that can be interacted with or
	// takes a tool.
	FCollisionObjectQueryParams Objects;
	Objects.AddObjectTypesToQuery(ECC_WorldStatic);
	Objects.AddObjectTypesToQuery(ECC_WorldDynamic);
	Objects.AddObjectTypesToQuery(ECC_Pawn);
	Objects.AddObjectTypesToQuery(ECC_PhysicsBody);
	FCollisionQueryParams Params(SCENE_QUERY_STAT(FarmInteractTarget), false, this);
	TArray<FOverlapResult> Overlaps;
	World->OverlapMultiByObjectType(Overlaps, Origin + Forward * (InteractReach * 0.5f), FQuat::Identity, Objects,
		FCollisionShape::MakeSphere(InteractReach * 0.6f), Params);

	TArray<AActor*> Actors;
	TArray<FVector> Points;
	for (const FOverlapResult& Overlap : Overlaps)
	{
		AActor* Actor = Overlap.GetActor();
		if (!Actor || Actor == this || Actor == Grid || Actors.Contains(Actor)) continue;
		if (!Actor->Implements<UInteractable>() && !Actor->Implements<UFarmToolTarget>()) continue;
		Actors.Add(Actor);
		// Score against the nearest point of the thing rather than its middle, so a long
		// counter in front of the player is in reach anywhere along it.
		FVector Closest = Actor->GetActorLocation();
		if (const UPrimitiveComponent* Component = Overlap.GetComponent())
		{
			FVector Point;
			if (Component->GetClosestPointOnCollision(Origin, Point) > 0.0f) Closest = Point;
		}
		Points.Add(Closest);
	}

	const int32 Pick = FarmTargeting::PickTarget(Origin, Forward, Points, InteractReach);
	SetHighlight(Actors.IsValidIndex(Pick) ? Actors[Pick] : nullptr);
	UpdateTargetMarker();
}

void APlayerCharacter::SetHighlight(AActor* NewTarget)
{
	if (InteractTarget.Get() == NewTarget) return;

	for (const TWeakObjectPtr<UPrimitiveComponent>& Primitive : HighlightedPrimitives)
	{
		if (Primitive.IsValid()) Primitive->SetRenderCustomDepth(false);
	}
	HighlightedPrimitives.Reset();

	InteractTarget = NewTarget;
	if (!NewTarget) return;

	// Custom depth is what an outline post-process reads, for when the level gets one.
	TArray<UPrimitiveComponent*> Primitives;
	NewTarget->GetComponents<UPrimitiveComponent>(Primitives);
	for (UPrimitiveComponent* Primitive : Primitives)
	{
		if (!Primitive->IsVisible()) continue;
		Primitive->SetRenderCustomDepth(true);
		HighlightedPrimitives.Add(Primitive);
	}
}

void APlayerCharacter::UpdateTargetMarker()
{
	if (!TargetMarker) return;

	// The plane mesh is 100 units square.
	if (AActor* Target = InteractTarget.Get())
	{
		FVector Center, Extent;
		Target->GetActorBounds(true, Center, Extent);
		const float Size = FMath::Max(Extent.X, Extent.Y) * 2.0f * 1.2f / 100.0f;
		// Under the target, but never down inside the ground tiles, where it would not show.
		float Floor = Center.Z - Extent.Z;
		if (Grid) Floor = FMath::Max(Floor, Grid->GetSurfaceHeight(Grid->WorldPositionToGrid(Center)));
		TargetMarker->SetWorldLocationAndRotation(FVector(Center.X, Center.Y, Floor + 2.0f),
			FRotator::ZeroRotator);
		TargetMarker->SetWorldScale3D(FVector(Size, Size, 1.0f));
		TargetMarker->SetVisibility(true);
		return;
	}

	if (Grid)
	{
		const FIntVector Column = FarmTargeting::FacingColumn(*Grid, GetActorLocation(), GetActorForwardVector());
		FIntVector Cell;
		// On top of the tile in front, or on the ground where one would go.
		const bool bHasTile = FarmTargeting::TopTile(*Grid, Column, Cell);
		if (!bHasTile) Cell = Column;
		// Just above the top of the tile (GridToWorldPosition is already in world space).
		const FIntPoint Flat(Cell.X, Cell.Y);
		FVector World = Grid->GridToWorldPosition(Flat);
		World.Z = Grid->GetSurfaceHeight(Flat) + 2.0f;
		const float Size = Grid->CellSize * 0.9f / 100.0f;
		TargetMarker->SetWorldLocationAndRotation(World,
			FRotator(0.0f, Grid->GetActorRotation().Yaw, 0.0f));
		TargetMarker->SetWorldScale3D(FVector(Size, Size, 1.0f));
		TargetMarker->SetVisibility(true);
		return;
	}

	TargetMarker->SetVisibility(false);
}

void APlayerCharacter::UpdatePlotMarkers()
{
	// Lays a marker on the ground over one grid cell, matching UpdateTargetMarker.
	auto PlaceMarker = [this](UStaticMeshComponent* Marker, bool bHasCell, const FIntPoint& Cell)
	{
		if (!Marker) return;
		if (!Grid || !bHasCell)
		{
			Marker->SetVisibility(false);
			return;
		}
		// The plane mesh is 100 units square.
		// Just above the tile top, and above the target square so both show on the same tile.
		FVector World = Grid->GridToWorldPosition(Cell);
		World.Z = Grid->GetSurfaceHeight(Cell) + 4.0f;
		const float Size = Grid->CellSize * 0.9f / 100.0f;
		Marker->SetWorldLocationAndRotation(World,
			FRotator(0.0f, Grid->GetActorRotation().Yaw, 0.0f));
		Marker->SetWorldScale3D(FVector(Size, Size, 1.0f));
		Marker->SetVisibility(true);
	};

	PlaceMarker(PlotStartMarker, bHasPlotStart, PlotStart);
	PlaceMarker(PlotEndMarker, bHasPlotEnd, PlotEnd);
}

void APlayerCharacter::Interact()
{
	AActor* Target = InteractTarget.Get();
	if (!Target)
	{
		// Nothing to talk to: pick the ripe crop in front, if there is one.
		ApplyTool(EFarmToolAction::Harvest, nullptr, nullptr);
		return;
	}

	if (IInteractable* Interactable = Cast<IInteractable>(Target))
	{
		Interactable->Interact(this, Cast<UPrimitiveComponent>(Target->GetRootComponent()));
		PlayActionAnimation(InteractAnimation);
		return;
	}
	if (Target->Implements<UFarmToolTarget>())
	{
		if (ApplyTool(EFarmToolAction::Harvest, nullptr, Target)) return;
		// Nothing to collect from a grown animal: the player may want to take it, to sell or move.
		if (AFarmAnimal* Animal = Cast<AFarmAnimal>(Target)) OfferToTakeAnimal(Animal);
	}
}

void APlayerCharacter::OfferToTakeAnimal(AFarmAnimal* Animal)
{
	if (!Animal || !Animal->CanBeTaken() || !InventoryComponent) return;
	UItemDataAsset* Item = Animal->GetGrownItem();
	if (InventoryComponent->GetAddableQuantity(Item) < 1)
	{
		UFarmAudioSubsystem::Play(this, EFarmSound::UIError);
		return;
	}

	UFarmMenuSubsystem* System = Menus();
	if (!System)
	{
		TakeAnimal(Animal);
		return;
	}
	// Taking an animal can't be undone into the same animal (it comes back hungry), so it asks
	// first. That also keeps a second press of E after collecting its wool from taking it.
	const FText Name = Item->GetItemData().DisplayName;
	System->AskConfirm(
		FText::Format(NSLOCTEXT("Animals", "TakeTitle", "Take the {0}?"), Name),
		FText::Format(NSLOCTEXT("Animals", "TakeQuestion",
			"It goes in your bag as a {0}. Sell it at the shop or the shipping cart, or put it in another pen."), Name),
		NSLOCTEXT("Animals", "TakeAccept", "Take It"), false,
		[WeakSelf = TWeakObjectPtr<APlayerCharacter>(this), WeakAnimal = TWeakObjectPtr<AFarmAnimal>(Animal)]()
		{
			if (APlayerCharacter* Self = WeakSelf.Get()) Self->TakeAnimal(WeakAnimal.Get());
		});
}

bool APlayerCharacter::TakeAnimal(AFarmAnimal* Animal)
{
	if (!Animal || !InventoryComponent) return false;
	const FVector Where = Animal->GetActorLocation();
	if (!Animal->TakeInto(InventoryComponent))
	{
		UFarmAudioSubsystem::Play(this, EFarmSound::UIError);
		return false;
	}
	UFarmAudioSubsystem::PlayAtLocation(this, EFarmSound::PickUp, Where);
	if (const TObjectPtr<UAnimSequenceBase>* Animation = ActionAnimations.Find(EFarmToolAction::PlaceAnimal)) PlayActionAnimation(*Animation);
	RefreshInteractTarget();
	return true;
}

void APlayerCharacter::OnUseTool()
{
	UseTool();
}

bool APlayerCharacter::UseTool()
{
	UItemDataAsset* Held = InventoryComponent ? InventoryComponent->GetHeldItem() : nullptr;
	const EFarmToolAction Action = FarmTools::ActionForItem(Held);
	if (Action != EFarmToolAction::None && ApplyTool(Action, Held, InteractTarget.Get()))
	{
		return true;
	}
	// Nothing in the tool system took it: let anything else listening for the held item
	// have a go (Blueprints built before the tool system).
	if (Held) OnHeldItemUseRequested.Broadcast(Held);
	return false;
}

namespace PlayerEffects
{
	// The particle effect a successful tool action plays, if any.
	bool EffectFor(EFarmToolAction Action, EFarmEffect& OutEffect)
	{
		switch (Action)
		{
		case EFarmToolAction::Clear: OutEffect = EFarmEffect::ClearTile; return true;
		case EFarmToolAction::Plant: OutEffect = EFarmEffect::Plant; return true;
		case EFarmToolAction::Water: OutEffect = EFarmEffect::Water; return true;
		case EFarmToolAction::Harvest: OutEffect = EFarmEffect::Harvest; return true;
		case EFarmToolAction::Feed: OutEffect = EFarmEffect::Feed; return true;
		default: return false;
		}
	}
}

FVector APlayerCharacter::FacingTileLocation() const
{
	if (!Grid) return GetActorLocation();
	const FIntVector Column = FarmTargeting::FacingColumn(*Grid, GetActorLocation(), GetActorForwardVector());
	const FIntPoint Cell(Column.X, Column.Y);
	FVector Location = Grid->GridToWorldPosition(Cell);
	Location.Z = Grid->GetSurfaceHeight(Cell);
	return Location;
}

bool APlayerCharacter::ApplyTool(EFarmToolAction Action, UItemDataAsset* Item, AActor* Target)
{
	if (Action == EFarmToolAction::None) return false;

	bool bDone = false;
	if (Target && Target->Implements<UFarmToolTarget>())
	{
		bDone = IFarmToolTarget::Execute_ApplyFarmTool(Target, Action, this, Item);
	}
	// The hoe clears the tile in front when there is nothing else to use it on.
	if (!bDone && Action == EFarmToolAction::Clear)
	{
		bDone = ClearFacingTile();
	}
	// Seeds, the watering can and an empty hand work on the crop tile in front.
	if (!bDone && (Action == EFarmToolAction::Plant || Action == EFarmToolAction::Water || Action == EFarmToolAction::Harvest))
	{
		bDone = UseToolOnFacingTile(Action, Item);
	}
	// A crate goes into the pen the player is facing or standing in, even with no animal in
	// it yet to aim at. Anywhere else it fails and the crate is kept (#15).
	if (!bDone && Action == EFarmToolAction::PlaceAnimal)
	{
		AAnimalPen* Pen = AAnimalPen::FindPenAt(GetWorld(), GetActorLocation() + GetActorForwardVector() * (InteractReach * 0.5f));
		if (!Pen) Pen = AAnimalPen::FindPenAt(GetWorld(), GetActorLocation());
		if (Pen && Pen != Target)
		{
			bDone = IFarmToolTarget::Execute_ApplyFarmTool(Pen, Action, this, Item);
			Target = Pen;
		}
	}

	if (!bDone)
	{
		// Only a real tool gets the error buzz: an empty hand finding nothing to harvest is
		// just a press of the button.
		if (Item) UFarmAudioSubsystem::Play(this, EFarmSound::UIError);
		return false;
	}

	if (Item && FarmTools::ConsumesItem(Action) && InventoryComponent)
	{
		InventoryComponent->ConsumeHeldItem(1);
	}

	EFarmSound Sound = EFarmSound::UIClick;
	switch (Action)
	{
	case EFarmToolAction::Clear: Sound = EFarmSound::ClearTile; break;
	case EFarmToolAction::Water: Sound = EFarmSound::Water; break;
	case EFarmToolAction::Feed: Sound = EFarmSound::Feed; break;
	case EFarmToolAction::Harvest: Sound = EFarmSound::Harvest; break;
	case EFarmToolAction::Plant: Sound = EFarmSound::Plant; break;
	case EFarmToolAction::PlaceAnimal: Sound = EFarmSound::Drop; break;
	default: break;
	}
	UFarmAudioSubsystem::PlayAtLocation(this, Sound, Target ? Target->GetActorLocation() : GetActorLocation());
	EFarmEffect Effect;
	if (PlayerEffects::EffectFor(Action, Effect))
	{
		// Tiles have no actor of their own: the effect goes on the tile in front.
		UFarmEffectsSubsystem::PlayAtLocation(this, Effect, Target ? Target->GetActorLocation() : FacingTileLocation());
	}
	if (const TObjectPtr<UAnimSequenceBase>* Animation = ActionAnimations.Find(Action)) PlayActionAnimation(*Animation);
	return true;
}

void APlayerCharacter::ToggleInventory()
{
	APlayerController* PC = Cast<APlayerController>(GetController());
	if (!PC || !PC->IsLocalController()) return;
	// Closes whichever panel is open (inventory or storage).
	if (OpenPanel)
	{
		ClosePanel();
		return;
	}
	UInventoryWidget* Widget = CreateWidget<UInventoryWidget>(PC, UInventoryWidget::StaticClass());
	if (!Widget) return;
	Widget->SetInventory(InventoryComponent);
	ShowPanel(Widget, FVector2D(940.0f, 560.0f), FAnchors(0.5f, 0.5f), FVector2D(0.5f, 0.5f), FVector2D::ZeroVector, true);
}

void APlayerCharacter::OpenStorage(UStorageComponent* Storage)
{
	APlayerController* PC = Cast<APlayerController>(GetController());
	if (!PC || !PC->IsLocalController() || !IsValid(Storage)) return;
	ClosePanel();
	UStorageWidget* Widget = CreateWidget<UStorageWidget>(PC, UStorageWidget::StaticClass());
	if (!Widget) return;
	Widget->SetInventories(InventoryComponent, Storage);
	ShowPanel(Widget, FVector2D(1180.0f, 640.0f), FAnchors(0.5f, 0.5f), FVector2D(0.5f, 0.5f), FVector2D::ZeroVector, true);
}

void APlayerCharacter::OpenShop(UShopComponent* Shop)
{
	APlayerController* PC = Cast<APlayerController>(GetController());
	if (!PC || !PC->IsLocalController() || !IsValid(Shop)) return;
	ClosePanel();
	UShopWidget* Widget = CreateWidget<UShopWidget>(PC, UShopWidget::StaticClass());
	if (!Widget) return;
	Widget->SetShop(Shop, InventoryComponent, CurrencyComponent);
	ShowPanel(Widget, FVector2D(720.0f, 640.0f), FAnchors(0.5f, 0.5f), FVector2D(0.5f, 0.5f), FVector2D::ZeroVector, true);
}

void APlayerCharacter::OpenOrders()
{
	APlayerController* PC = Cast<APlayerController>(GetController());
	if (!PC || !PC->IsLocalController() || !OrdersComponent) return;
	ClosePanel();
	UOrderBoardWidget* Widget = CreateWidget<UOrderBoardWidget>(PC, UOrderBoardWidget::StaticClass());
	if (!Widget) return;
	Widget->SetOrders(OrdersComponent, InventoryComponent, CurrencyComponent);
	ShowPanel(Widget, FVector2D(720.0f, 600.0f), FAnchors(0.5f, 0.5f), FVector2D(0.5f, 0.5f), FVector2D::ZeroVector, true);
}

void APlayerCharacter::ToggleJournal()
{
	APlayerController* PC = Cast<APlayerController>(GetController());
	if (!PC || !PC->IsLocalController() || !MilestonesComponent) return;
	if (Cast<UFarmJournalWidget>(OpenPanel))
	{
		ClosePanel();
		return;
	}
	ClosePanel();
	UFarmJournalWidget* Widget = CreateWidget<UFarmJournalWidget>(PC, UFarmJournalWidget::StaticClass());
	if (!Widget) return;
	Widget->SetMilestones(MilestonesComponent);
	ShowPanel(Widget, FVector2D(760.0f, 640.0f), FAnchors(0.5f, 0.5f), FVector2D(0.5f, 0.5f), FVector2D::ZeroVector, true);
}

void APlayerCharacter::ToggleBuildMode()
{
	APlayerController* PC = Cast<APlayerController>(GetController());
	if (!PC || !PC->IsLocalController()) return;
	if (Cast<UBuildModeWidget>(OpenPanel))
	{
		ClosePanel();
		return;
	}
	ClosePanel();
	UBuildModeWidget* Widget = CreateWidget<UBuildModeWidget>(PC, UBuildModeWidget::StaticClass());
	if (!Widget) return;
	BuildModeComponent->Enter();
	Widget->SetBuildMode(BuildModeComponent);
	// Docked on the right and non-blocking so the player can walk the preview into place.
	ShowPanel(Widget, FVector2D(360.0f, 560.0f), FAnchors(1.0f, 0.5f), FVector2D(1.0f, 0.5f), FVector2D(-24.0f, 0.0f), false);
}

void APlayerCharacter::ShowPanel(UUserWidget* Panel, const FVector2D& Size, const FAnchors& Anchors,
	const FVector2D& Alignment, const FVector2D& Offset, bool bBlockMovement)
{
	APlayerController* PC = Cast<APlayerController>(GetController());
	if (!PC || !Panel) return;
	OpenPanel = Panel;
	UFarmAudioSubsystem::Play(this, EFarmSound::UIOpen);
	// Set the whole viewport slot at once. UUserWidget::SetPositionInViewport and
	// SetDesiredSizeInViewport each reset the anchors to the top-left corner, which
	// would leave a centred panel hanging off the top-left of the screen.
	UGameViewportSubsystem* Viewport = UGameViewportSubsystem::Get();
	if (PanelBackdrop) PanelBackdrop->RemoveFromParent();
	PanelBackdrop = nullptr;
	if (bBlockMovement && Viewport)
	{
		PanelBackdrop = CreateWidget<UFarmBackdropWidget>(PC, UFarmBackdropWidget::StaticClass());
		if (PanelBackdrop)
		{
			FGameViewportWidgetSlot BackdropSlot;
			BackdropSlot.Anchors = FAnchors(0.0f, 0.0f, 1.0f, 1.0f);
			BackdropSlot.Offsets = FMargin(0.0f);
			BackdropSlot.ZOrder = 9;
			Viewport->AddWidget(PanelBackdrop, BackdropSlot);
		}
	}
	FGameViewportWidgetSlot ViewportSlot;
	ViewportSlot.Anchors = Anchors;
	ViewportSlot.Alignment = Alignment;
	ViewportSlot.Offsets = FMargin(Offset.X, Offset.Y, Size.X, Size.Y);
	ViewportSlot.ZOrder = 10;
	if (Viewport)
	{
		Viewport->AddWidget(Panel, ViewportSlot);
	}
	else
	{
		Panel->AddToViewport(10);
	}
	FInputModeGameAndUI Mode;
	Mode.SetWidgetToFocus(Panel->TakeWidget());
	Mode.SetHideCursorDuringCapture(false);
	PC->SetInputMode(Mode);
	PC->bShowMouseCursor = true;
	bPanelBlocksMovement = bBlockMovement;
	if (bBlockMovement)
	{
		PC->SetIgnoreMoveInput(true);
		PC->SetIgnoreLookInput(true);
	}
}

void APlayerCharacter::ClosePanel()
{
	if (!OpenPanel) return;
	if (Cast<UBuildModeWidget>(OpenPanel) && BuildModeComponent) BuildModeComponent->Exit();
	OpenPanel->RemoveFromParent();
	if (PanelBackdrop)
	{
		PanelBackdrop->RemoveFromParent();
		PanelBackdrop = nullptr;
	}
	UFarmAudioSubsystem::Play(this, EFarmSound::UIClose);
	OpenPanel = nullptr;
	const bool bWasBlocking = bPanelBlocksMovement;
	bPanelBlocksMovement = false;
	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		PC->SetInputMode(FInputModeGameOnly());
		PC->bShowMouseCursor = false;
		if (bWasBlocking)
		{
			PC->SetIgnoreMoveInput(false);
			PC->SetIgnoreLookInput(false);
		}
	}
}

void APlayerCharacter::DropHeldItem()
{
	InventoryComponent->DropHeldItem();
}

bool APlayerCharacter::ClearFacingTile()
{
	if (!Grid) return false;
	const FIntVector Column = FarmTargeting::FacingColumn(*Grid, GetActorLocation(), GetActorForwardVector());
	const FIntPoint Cell(Column.X, Column.Y);
	// Overgrown land clears, and only that counts toward progress.
	if (Grid->ClearAt(Cell))
	{
		if (ProgressComponent) ProgressComponent->AddTilesCleared(1);
		DropClearedMaterial(Cell);
		UFirstDayGuideComponent::Report(this, EGuideStep::ClearTile);
		return true;
	}
	// Cleared land tills into a one-tile field, ready for seeds.
	if (Grid->CreatePlot(Cell, Cell, Field) == nullptr) return false;
	UFirstDayGuideComponent::Report(this, EGuideStep::PlacePlot);
	return true;
}

void APlayerCharacter::DropBuildMaterials(const FBuildCost& Materials)
{
	if (Materials.IsFree() || !ItemCatalog || !GetWorld()) return;
	int32 Index = 0;
	for (const TPair<FName, int32>& Entry : { TPair<FName, int32>(TEXT("Wood"), Materials.Wood), TPair<FName, int32>(TEXT("Stone"), Materials.Stone) })
	{
		UItemDataAsset* Material = Entry.Value > 0 ? ItemCatalog->FindItem(Entry.Key) : nullptr;
		if (!Material) continue;
		const FVector Location = GetActorLocation() + GetActorRightVector() * (Index++ * 60.0f - 30.0f) - FVector(0.0f, 0.0f, 50.0f);
		const FTransform Transform(FRotator::ZeroRotator, Location);
		AItemPickup* Pickup = GetWorld()->SpawnActorDeferred<AItemPickup>(AItemPickup::StaticClass(), Transform, nullptr, nullptr,
			ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
		if (!Pickup) continue;
		Pickup->Item = Material;
		Pickup->Quantity = Entry.Value;
		UGameplayStatics::FinishSpawningActor(Pickup, Transform);
	}
}

void APlayerCharacter::DropClearedMaterial(FIntPoint Cell)
{
	if (!Grid || !ItemCatalog || !GetWorld()) return;
	// Alternate so both building materials turn up while clearing.
	const FName ItemID = (ClearedDropCount++ % 2 == 0) ? FName(TEXT("Wood")) : FName(TEXT("Stone"));
	UItemDataAsset* Material = ItemCatalog->FindItem(ItemID);
	if (!Material) return;
	FVector Location = Grid->GridToWorldPosition(Cell);
	Location.Z = Grid->GetSurfaceHeight(Cell) + 30.0f;
	const FTransform Transform(FRotator::ZeroRotator, Location);
	AItemPickup* Pickup = GetWorld()->SpawnActorDeferred<AItemPickup>(AItemPickup::StaticClass(), Transform, nullptr, nullptr,
		ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (!Pickup) return;
	Pickup->Item = Material;
	Pickup->Quantity = 1;
	Pickup->bCollectOnOverlap = true;
	UGameplayStatics::FinishSpawningActor(Pickup, Transform);
}

bool APlayerCharacter::UseToolOnFacingTile(EFarmToolAction Action, UItemDataAsset* Item)
{
	if (!Grid) return false;
	const FIntVector Column = FarmTargeting::FacingColumn(*Grid, GetActorLocation(), GetActorForwardVector());
	const FIntPoint Cell(Column.X, Column.Y);

	switch (Action)
	{
	case EFarmToolAction::Plant:
	{
		const EPlantType Plant = Item ? ATileGrid::PlantForSeed(Item->GetItemData().ItemID) : NoPlant;
		if (Plant == NoPlant || !Grid->PlantAt(Cell, Plant)) return false;
		UFirstDayGuideComponent::Report(this, EGuideStep::Plant);
		return true;
	}
	case EFarmToolAction::Water:
		if (!Grid->WaterAt(Cell)) return false;
		UFirstDayGuideComponent::Report(this, EGuideStep::Water);
		return true;
	case EFarmToolAction::Harvest:
	{
		const FTileData* Tile = Grid->GetTile(Cell);
		if (!Tile || Tile->PlantType == NoPlant || Tile->Growth < 1.0f) return false;
		// Leave the crop in the ground if there is nowhere to put it.
		UItemDataAsset* Crop = ItemCatalog ? ItemCatalog->FindItem(ATileGrid::CropItemFor(Tile->PlantType)) : nullptr;
		if (!Crop || !InventoryComponent || InventoryComponent->GetAddableQuantity(Crop) < 1) return false;
		if (Grid->HarvestAt(Cell) == NoPlant) return false;
		InventoryComponent->AddItems(Crop, 1);
		// Harvesting proves the crop grew, in case the ripening went unseen.
		UFirstDayGuideComponent::Report(this, EGuideStep::WaitForGrowth);
		return true;
	}
	default:
		return false;
	}
}

void APlayerCharacter::SetPlotStart()
{
	if (!Grid) return;
	const FIntVector Column = FarmTargeting::FacingColumn(*Grid, GetActorLocation(), GetActorForwardVector());
	const FIntPoint Cell(Column.X, Column.Y);
	const FTileData* Tile = Grid->GetTile(Cell);
	if (Tile && Tile->Type == PlaceholderTile)
	{
		PlotStart = Cell;
		bHasPlotStart = true;
		FinishPlotIfComplete();
	}
}

void APlayerCharacter::SetPlotEnd()
{
	if (!Grid) return;
	const FIntVector Column = FarmTargeting::FacingColumn(*Grid, GetActorLocation(), GetActorForwardVector());
	const FIntPoint Cell(Column.X, Column.Y);
	const FTileData* Tile = Grid->GetTile(Cell);
	if (Tile && Tile->Type == PlaceholderTile)
	{
		PlotEnd = Cell;
		bHasPlotEnd = true;
		FinishPlotIfComplete();
	}
}

void APlayerCharacter::SkipGuide()
{
	if (GuideComponent) GuideComponent->Skip();
}

void APlayerCharacter::ToggleSettings()
{
	UFarmMenuSubsystem* System = Menus();
	if (!System) return;
	// F10 during play opens settings as a screen of its own, so Esc or Done goes straight back
	// to the farm. Reached from the title or pause screen it sits on top of them instead, and
	// closing it returns there.
	if (System->Current() == EFarmMenu::Settings)
	{
		System->Back();
	}
	else if (System->IsOpen())
	{
		System->Push(EFarmMenu::Settings);
	}
	else
	{
		System->Open(EFarmMenu::Settings);
	}
}

void APlayerCharacter::TogglePauseMenu()
{
	// An open inventory, shop or build panel handles Esc itself while it holds focus, so
	// getting here means the player is either out in the farm or already in a menu.
	if (OpenPanel) return;
	if (UFarmMenuSubsystem* System = Menus()) System->TogglePauseMenu();
}

void APlayerCharacter::ShowMainMenu()
{
	if (UFarmMenuSubsystem* System = Menus()) System->Open(EFarmMenu::MainMenu);
}

void APlayerCharacter::CloseMenus()
{
	if (UFarmMenuSubsystem* System = Menus()) System->CloseAll();
}

void APlayerCharacter::CloseGameplayPanel()
{
	ClosePanel();
}

UFarmMenuSubsystem* APlayerCharacter::Menus() const
{
	const APlayerController* PC = Cast<APlayerController>(GetController());
	if (!PC || !PC->IsLocalController()) return nullptr;
	ULocalPlayer* LocalPlayer = PC->GetLocalPlayer();
	return LocalPlayer ? LocalPlayer->GetSubsystem<UFarmMenuSubsystem>() : nullptr;
}

void APlayerCharacter::FinishPlotIfComplete()
{
	if (bHasPlotStart && bHasPlotEnd)
	{
		const FIntPoint Min(FMath::Min(PlotStart.X, PlotEnd.X), FMath::Min(PlotStart.Y, PlotEnd.Y));
		const FIntPoint Max(FMath::Max(PlotStart.X, PlotEnd.X), FMath::Max(PlotStart.Y, PlotEnd.Y));
		const int32 CellCount = (Max.X - Min.X + 1) * (Max.Y - Min.Y + 1);
		OnPlotAreaSelected.Broadcast(Min, Max, CellCount);

		// Reset after broadcasting, so listeners see the selection while handling it.
		bHasPlotStart = false;
		bHasPlotEnd = false;
		PlotStart = FIntPoint::NoneValue;
		PlotEnd = FIntPoint::NoneValue;
	}
	UpdatePlotMarkers();
}