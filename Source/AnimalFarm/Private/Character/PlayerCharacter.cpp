// Fill out your copyright notice in the Description page of Project Settings.


#include "Character/PlayerCharacter.h"

#include "EnhancedInputComponent.h"
#include "BaseGizmos/GizmoElementArrowHead.h"
#include "Camera/CameraComponent.h"
#include "Components/BuildModeComponent.h"
#include "Components/CurrencyComponent.h"
#include "Components/InventoryComponent.h"
#include "Components/ShopComponent.h"
#include "Components/StorageComponent.h"
#include "Core/AnimalFarmPlayerController.h"
#include "Blueprint/GameViewportSubsystem.h"
#include "Data/ItemDataAsset.h"
#include "Engine/Engine.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Interactable/Crate.h"
#include "Interactable/Safe.h"
#include "Interactable/Shrine.h"
#include "UI/BuildModeWidget.h"
#include "UI/InventoryWidget.h"
#include "UI/ShopWidget.h"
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
}

// Called to bind functionality to input
void APlayerCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
	PlayerInputComponent->BindKey(EKeys::I, IE_Pressed, this, &APlayerCharacter::ToggleInventory);
	PlayerInputComponent->BindKey(EKeys::G, IE_Pressed, this, &APlayerCharacter::DropHeldItem);
	PlayerInputComponent->BindKey(EKeys::B, IE_Pressed, this, &APlayerCharacter::ToggleBuildMode);
	
	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		// Default Actions
		EnhancedInputComponent->BindAction(LookAction, ETriggerEvent::Triggered, this, &APlayerCharacter::Look);
		
		// Move
		EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &APlayerCharacter::Move);
		
		// Interact
		EnhancedInputComponent->BindAction(InteractAction, ETriggerEvent::Completed, this, &APlayerCharacter::Interact);
		
		// Jump
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Started, this, &APlayerCharacter::OnJumpStart);
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Ongoing, this, &APlayerCharacter::OnJumpOngoing);
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Completed, this, &APlayerCharacter::OnJumpCompleted);
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Canceled, this, &APlayerCharacter::OnJumpCanceled);
		
		// Fly
		EnhancedInputComponent->BindAction(FlyAction, ETriggerEvent::Triggered, this, &APlayerCharacter::Fly);
		
		// Land
		EnhancedInputComponent->BindAction(LandAction, ETriggerEvent::Started, this, &APlayerCharacter::Land);
		
		// Use Item
		EnhancedInputComponent->BindAction(UseItemAction, ETriggerEvent::Completed, this, &APlayerCharacter::UseItem);
		
		
		
	}
}

void APlayerCharacter::RestoreEnergy(float Amount)
{
	// if (GEngine)
	// {
	// 	
	// 	GEngine->AddOnScreenDebugMessage(-1, 3.0f, FColor::Green, FString::Printf(TEXT("Restoring %f"), Amount));
	// }
	
	Energy = FMath::Clamp(Energy + Amount, 0.0f, MaxEnergy);
	OnEnergyChanged.Broadcast(Energy, MaxEnergy);
}

// Called when the game starts or when spawned
void APlayerCharacter::BeginPlay()
{
	Super::BeginPlay();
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
	
	// if (AShrine* Shrine = Cast<AShrine>(HitActor))
	// {
	// 	Shrine->Activate();
	// }
	// else if (ACrate* Crate = Cast<ACrate>(HitActor))
	// {
	// 	Crate->Open();
	// }
	// else if (ASafe* Safe = Cast<ASafe>(HitActor))
	// {
	// 	if (HitComponent == Safe->LootMesh)
	// 	{
	// 		Safe->CollectLoot();
	// 	}
	// 	else
	// 	{
	// 		Safe->Open();
	// 	}
	// }
}

void APlayerCharacter::OnJumpStart()
{
	if (!CanJump()) return;
	
	bIsPoweringUp = true;
	Jump();
}

void APlayerCharacter::OnJumpOngoing()
{
	if (!bIsPoweringUp) return;
	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(-1, 0.1f, FColor::Green, TEXT("Powering up"));
	}
}

void APlayerCharacter::OnJumpCanceled()
{
	if (!bIsPoweringUp) return;
	bIsPoweringUp = false;
	StopJumping();
}

void APlayerCharacter::OnJumpCompleted()
{
	if (!bIsPoweringUp) return;
	bIsPoweringUp = false;
	
	if (Energy == 0.0f) return;
	
	//bUseControllerRotationPitch = true;
	
	GetCharacterMovement()->SetMovementMode(MOVE_Flying);
	
	if (AAnimalFarmPlayerController* PC = Cast<AAnimalFarmPlayerController>(GetController()))
	{
		PC->AddInputFlyingContext();
	}
	
}


void APlayerCharacter::Fly(const FInputActionValue& Value)
{
	if (!GetController()) return;
	
	RestoreEnergy(-0.5f);
	if (Energy == 0.0f)
	{
		Land();
		return;
	}
	
	FVector FlyVector = Value.Get<FVector>();
	
	const FRotator ControlRotation = Controller->GetControlRotation();
	
	// get the forward direction from the controller rotation
	const FVector ForwardDirection = FRotationMatrix(ControlRotation).GetUnitAxis(EAxis::X);
	
	// keep strafing locked to the horizontal on the yaw plane
	const FRotator YawRotation(0, ControlRotation.Yaw, 0);
	const FVector RightDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);
	
	const FVector UpDirection = FVector::UpVector;
	
	AddMovementInput(ForwardDirection, FlyVector.X);
	AddMovementInput(RightDirection, FlyVector.Y);
	AddMovementInput(UpDirection, FlyVector.Z);
}

void APlayerCharacter::Land()
{
	GetCharacterMovement()->SetMovementMode(MOVE_Walking);
	//bUseControllerRotationPitch = false;
	
	if (AAnimalFarmPlayerController* PC = Cast<AAnimalFarmPlayerController>(GetController()))
	{
		PC->RemoveInputFlyingContext();
		
	}
}

void APlayerCharacter::UseItem(const FInputActionValue& Value)
{
	if (UItemDataAsset* Item = InventoryComponent->GetHeldItem())
	{
		const FItemData Data = Item->GetItemData();
		if (Data.ItemType == EItemType::Potion)
		{
			if (InventoryComponent->ConsumeHeldItem()) RestoreEnergy(Data.RestoreAmount);
		}
		else
		{
			OnHeldItemUseRequested.Broadcast(Item);
		}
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
	ShowPanel(Widget, FVector2D(800.0f, 560.0f), FAnchors(0.5f, 0.5f), FVector2D(0.5f, 0.5f), FVector2D::ZeroVector, true);
}

void APlayerCharacter::OpenStorage(UStorageComponent* Storage)
{
	APlayerController* PC = Cast<APlayerController>(GetController());
	if (!PC || !PC->IsLocalController() || !IsValid(Storage)) return;
	ClosePanel();
	UStorageWidget* Widget = CreateWidget<UStorageWidget>(PC, UStorageWidget::StaticClass());
	if (!Widget) return;
	Widget->SetInventories(InventoryComponent, Storage);
	ShowPanel(Widget, FVector2D(1340.0f, 620.0f), FAnchors(0.5f, 0.5f), FVector2D(0.5f, 0.5f), FVector2D::ZeroVector, true);
}

void APlayerCharacter::OpenShop(UShopComponent* Shop)
{
	APlayerController* PC = Cast<APlayerController>(GetController());
	if (!PC || !PC->IsLocalController() || !IsValid(Shop)) return;
	ClosePanel();
	UShopWidget* Widget = CreateWidget<UShopWidget>(PC, UShopWidget::StaticClass());
	if (!Widget) return;
	Widget->SetShop(Shop, InventoryComponent, CurrencyComponent);
	ShowPanel(Widget, FVector2D(760.0f, 620.0f), FAnchors(0.5f, 0.5f), FVector2D(0.5f, 0.5f), FVector2D::ZeroVector, true);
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
	ShowPanel(Widget, FVector2D(360.0f, 520.0f), FAnchors(1.0f, 0.5f), FVector2D(1.0f, 0.5f), FVector2D(-24.0f, 0.0f), false);
}

void APlayerCharacter::ShowPanel(UUserWidget* Panel, const FVector2D& Size, const FAnchors& Anchors,
	const FVector2D& Alignment, const FVector2D& Offset, bool bBlockMovement)
{
	APlayerController* PC = Cast<APlayerController>(GetController());
	if (!PC || !Panel) return;
	OpenPanel = Panel;
	// Set the whole viewport slot at once. UUserWidget::SetPositionInViewport and
	// SetDesiredSizeInViewport each reset the anchors to the top-left corner, which
	// would leave a centred panel hanging off the top-left of the screen.
	FGameViewportWidgetSlot ViewportSlot;
	ViewportSlot.Anchors = Anchors;
	ViewportSlot.Alignment = Alignment;
	ViewportSlot.Offsets = FMargin(Offset.X, Offset.Y, Size.X, Size.Y);
	ViewportSlot.ZOrder = 10;
	if (UGameViewportSubsystem* Viewport = UGameViewportSubsystem::Get(GetWorld()))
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





