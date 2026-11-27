// Fill out your copyright notice in the Description page of Project Settings.


#include "Character/PlayerCharacter.h"

#include "EnhancedInputComponent.h"
#include "Audio/FarmAudioSubsystem.h"
#include "Camera/CameraComponent.h"
#include "Components/BuildModeComponent.h"
#include "Components/CurrencyComponent.h"
#include "Components/FirstDayGuideComponent.h"
#include "Components/InventoryComponent.h"
#include "Components/ShopComponent.h"
#include "Components/StorageComponent.h"
#include "Blueprint/GameViewportSubsystem.h"
#include "Data/ItemDataAsset.h"
#include "GameFramework/SpringArmComponent.h"
#include "Interactable/Interactable.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"
#include "Tilemap/TileGrid.h"
#include "UI/BuildModeWidget.h"
#include "UI/FarmPanelWidget.h"
#include "UI/InventoryWidget.h"
#include "UI/MainMenuWidget.h"
#include "UI/PauseMenuWidget.h"
#include "UI/SaveSlotWidget.h"
#include "UI/ShopWidget.h"
#include "UI/SettingsWidget.h"
#include "UI/StorageWidget.h"


// Sets default values
APlayerCharacter::APlayerCharacter()
{
	// Set this character to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;
	
	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = 300.0f;
	CameraBoom->bUsePawnControlRotation = true;
	
	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;
	
	InventoryComponent = CreateDefaultSubobject<UInventoryComponent>(TEXT("InventoryComponent"));
	CurrencyComponent = CreateDefaultSubobject<UCurrencyComponent>(TEXT("CurrencyComponent"));
	BuildModeComponent = CreateDefaultSubobject<UBuildModeComponent>(TEXT("BuildModeComponent"));
	GuideComponent = CreateDefaultSubobject<UFirstDayGuideComponent>(TEXT("GuideComponent"));
}

// Called to bind functionality to input
void APlayerCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
	PlayerInputComponent->BindKey(EKeys::I, IE_Pressed, this, &APlayerCharacter::ToggleInventory);
	PlayerInputComponent->BindKey(EKeys::G, IE_Pressed, this, &APlayerCharacter::DropHeldItem);
	PlayerInputComponent->BindKey(EKeys::B, IE_Pressed, this, &APlayerCharacter::ToggleBuildMode);
	PlayerInputComponent->BindKey(EKeys::F1, IE_Pressed, this, &APlayerCharacter::SkipGuide);
	PlayerInputComponent->BindKey(EKeys::F10, IE_Pressed, this, &APlayerCharacter::ToggleSettings);
	// Esc also closes an open panel, which each panel handles itself while it has focus.
	PlayerInputComponent->BindKey(EKeys::Escape, IE_Pressed, this, &APlayerCharacter::TogglePauseMenu);
	
	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		// Default Actions
		EnhancedInputComponent->BindAction(LookAction, ETriggerEvent::Triggered, this, &APlayerCharacter::Look);
		
		// Move
		EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &APlayerCharacter::Move);
		
		// Interact
		EnhancedInputComponent->BindAction(InteractAction, ETriggerEvent::Completed, this, &APlayerCharacter::Interact);
		
		// Jump
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Started, this, &ACharacter::Jump);
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Completed, this, &ACharacter::StopJumping);

		// Use Item
		EnhancedInputComponent->BindAction(UseItemAction, ETriggerEvent::Completed, this, &APlayerCharacter::UseItem);
		
		// Tile Interactions
		EnhancedInputComponent->BindAction(PlaceTileAction, ETriggerEvent::Started, this, &APlayerCharacter::PlaceTile);
		EnhancedInputComponent->BindAction(RemoveTileAction, ETriggerEvent::Started, this, &APlayerCharacter::RemoveTile);
		
	}
}

// Called when the game starts or when spawned
void APlayerCharacter::BeginPlay()
{
	Super::BeginPlay();

	Grid = Cast<ATileGrid>(UGameplayStatics::GetActorOfClass(GetWorld(), ATileGrid::StaticClass()));
	if (!Grid)
	{
		UE_LOG(LogTemp, Warning, TEXT("PlayerCharacter: no TileGrid found in the level"));
	}

	// The title screen waits a tick so the controller has finished possessing the pawn
	// before the menu asks for focus.
	if (bShowMainMenuOnStart)
	{
		GetWorldTimerManager().SetTimerForNextTick(this, &APlayerCharacter::ShowMainMenu);
	}
}

void APlayerCharacter::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	ClosePanel();
	Super::EndPlay(EndPlayReason);
}

// Called every frame
void APlayerCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
}

void APlayerCharacter::Look(const FInputActionValue& Value)
{
	if (!GetController()) return;
	
	FVector2D LookAxisVector = Value.Get<FVector2D>();
	AddControllerYawInput(LookAxisVector.X);
	AddControllerPitchInput(LookAxisVector.Y);
}

void APlayerCharacter::Move(const FInputActionValue& Value)
{
	if (!GetController()) return;
	
	FVector2D MovementVector = Value.Get<FVector2D>();
	AddMovementInput(GetActorForwardVector(), MovementVector.X);
	AddMovementInput(GetActorRightVector(), MovementVector.Y);
}

void APlayerCharacter::Interact()
{
	FVector StartLocation;
	FRotator ViewRotation;
	
	GetActorEyesViewPoint(StartLocation, ViewRotation);
	
	FVector ForwardVector = ViewRotation.Vector();
	
	FVector EndLocation = StartLocation + (ForwardVector * 200);
	
	FHitResult HitResult;
	FCollisionQueryParams TraceParams;
	TraceParams.AddIgnoredActor(this);
	
	// bool bHit = GetWorld()->LineTraceSingleByChannel(
	// 	HitResult,
	// 	StartLocation,
	// 	EndLocation, 
	// 	ECC_Visibility,
	// 	TraceParams);
	//
	// FColor LineColor = bHit ? FColor::Green : FColor::Red;
	//
	// DrawDebugLine(
	// 	GetWorld(), 
	// 	StartLocation, 
	// 	EndLocation, LineColor, 
	// 	false, 
	// 	2.0f, 
	// 	0, 
	// 	1.5f);
	
	FCollisionShape Sphere = FCollisionShape::MakeSphere(130.0f);
	
	bool bHit = GetWorld()->SweepSingleByChannel(
		HitResult, 
		StartLocation, 
		EndLocation,
		FQuat::Identity,
		ECC_Visibility,
		Sphere,
		TraceParams);
	
	DrawDebugSphere(
		GetWorld(),
		HitResult.Location,
		130.0f,
		12,
		FColor::Yellow,
		false,
		2.0f);
	
	if (!bHit) return;
	
	AActor* HitActor = HitResult.GetActor();
	UPrimitiveComponent* HitComponent = HitResult.GetComponent();
	
	if (!HitActor) return;
	
	if (IInteractable* Interactable = Cast<IInteractable>(HitActor))
	{
		Interactable->Interact(this,HitComponent);
	}
}

void APlayerCharacter::UseItem(const FInputActionValue& Value)
{
	if (UItemDataAsset* Item = InventoryComponent->GetHeldItem())
	{
		OnHeldItemUseRequested.Broadcast(Item);
	}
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
	ShowPanel(Widget, FVector2D(720.0f, 600.0f), FAnchors(0.5f, 0.5f), FVector2D(0.5f, 0.5f), FVector2D::ZeroVector, true);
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

bool APlayerCharacter::TraceFromView(FHitResult& OutHit, float Distance) const
{
	if (!GetController()) return false;

	FVector Start; FRotator Rot;
	GetController()->GetPlayerViewPoint(Start, Rot);
	const FVector End = Start + Rot.Vector() * Distance;

	FCollisionQueryParams Params;
	Params.AddIgnoredActor(this);
	return GetWorld()->LineTraceSingleByChannel(OutHit, Start, End, ECC_Visibility, Params);
}

void APlayerCharacter::PlaceTile(const FInputActionValue& Value)
{
	if (!Grid) return;

	FHitResult Hit;
	if (!TraceFromView(Hit)) return;

	Grid->PlaceTile(Grid->HitToPlaceCell(Hit));
}

void APlayerCharacter::RemoveTile(const FInputActionValue& Value)
{
	if (!Grid) return;

	FHitResult Hit;
	if (!TraceFromView(Hit)) return;

	if (Hit.GetActor() != Grid) return;

	Grid->RemoveTile(Grid->HitToRemoveCell(Hit));
}




void APlayerCharacter::SkipGuide()
{
	if (GuideComponent) GuideComponent->Skip();
}

void APlayerCharacter::ToggleSettings()
{
	if (Cast<USettingsWidget>(OpenPanel))
	{
		const EFarmMenu Origin = MenuOrigin;
		ClosePanel();
		MenuOrigin = EFarmMenu::None;
		// Settings reached from a menu goes back to it. F10 during play returns to the farm.
		switch (Origin)
		{
		case EFarmMenu::MainMenu: ShowMainMenu(); break;
		case EFarmMenu::PauseMenu: ShowPauseMenu(); break;
		default: SetFarmPaused(false); break;
		}
		return;
	}
	OpenSettingsFrom(EFarmMenu::None);
}

void APlayerCharacter::OpenSettingsFrom(EFarmMenu Origin)
{
	APlayerController* PC = Cast<APlayerController>(GetController());
	if (!PC || !PC->IsLocalController()) return;
	ClosePanel();
	MenuOrigin = Origin;
	USettingsWidget* Widget = CreateWidget<USettingsWidget>(PC, USettingsWidget::StaticClass());
	if (!Widget) return;
	ShowPanel(Widget, FVector2D(660.0f, 680.0f), FAnchors(0.5f, 0.5f), FVector2D(0.5f, 0.5f), FVector2D::ZeroVector, true);
}

void APlayerCharacter::ShowMainMenu()
{
	APlayerController* PC = Cast<APlayerController>(GetController());
	if (!PC || !PC->IsLocalController()) return;
	ClosePanel();
	MenuOrigin = EFarmMenu::None;
	UMainMenuWidget* Widget = CreateWidget<UMainMenuWidget>(PC, UMainMenuWidget::StaticClass());
	if (!Widget) return;
	ShowPanel(Widget, FVector2D(460.0f, 580.0f), FAnchors(0.5f, 0.5f), FVector2D(0.5f, 0.5f), FVector2D::ZeroVector, true);
	// The farm holds still behind the title screen, as it does for the pause menu.
	SetFarmPaused(true);
}

void APlayerCharacter::ShowPauseMenu()
{
	APlayerController* PC = Cast<APlayerController>(GetController());
	if (!PC || !PC->IsLocalController()) return;
	ClosePanel();
	MenuOrigin = EFarmMenu::None;
	UPauseMenuWidget* Widget = CreateWidget<UPauseMenuWidget>(PC, UPauseMenuWidget::StaticClass());
	if (!Widget) return;
	ShowPanel(Widget, FVector2D(420.0f, 520.0f), FAnchors(0.5f, 0.5f), FVector2D(0.5f, 0.5f), FVector2D::ZeroVector, true);
	SetFarmPaused(true);
}

void APlayerCharacter::TogglePauseMenu()
{
	if (Cast<UPauseMenuWidget>(OpenPanel))
	{
		CloseMenus();
		return;
	}
	// Esc must not dismiss the title screen, and an open inventory, shop or build panel
	// handles Esc itself while it holds focus.
	if (OpenPanel) return;
	ShowPauseMenu();
}

void APlayerCharacter::CloseMenus()
{
	ClosePanel();
	MenuOrigin = EFarmMenu::None;
	SetFarmPaused(false);
}

void APlayerCharacter::OpenSaveSlots(bool bSaving, EFarmMenu Origin)
{
	APlayerController* PC = Cast<APlayerController>(GetController());
	if (!PC || !PC->IsLocalController()) return;
	ClosePanel();
	MenuOrigin = Origin;
	USaveSlotWidget* Widget = CreateWidget<USaveSlotWidget>(PC, USaveSlotWidget::StaticClass());
	if (!Widget) return;
	// Configure before the panel is shown: the slot rows are built when it takes its
	// Slate widget, and they read the save/load mode.
	Widget->Configure(bSaving, Origin);
	ShowPanel(Widget, FVector2D(520.0f, 560.0f), FAnchors(0.5f, 0.5f), FVector2D(0.5f, 0.5f), FVector2D::ZeroVector, true);
}

void APlayerCharacter::SetFarmPaused(bool bPaused)
{
	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		PC->SetPause(bPaused);
	}
}
