#include "Components/FirstDayGuideComponent.h"

#include "Audio/FarmAudioSubsystem.h"
#include "Blueprint/GameViewportSubsystem.h"
#include "Components/BuildModeComponent.h"
#include "Components/InventoryComponent.h"
#include "Data/ItemDataAsset.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "UI/GuidePromptWidget.h"

UFirstDayGuideComponent::UFirstDayGuideComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

FText UFirstDayGuideComponent::GetPromptText(EGuideStep Step)
{
	switch (Step)
	{
	case EGuideStep::ClearTile: return NSLOCTEXT("Guide", "ClearTile", "Hold the hoe (1) and press Space on overgrown ground to clear a tile.");
	case EGuideStep::PickUpMaterials: return NSLOCTEXT("Guide", "PickUp", "Clearing dropped some wood or stone. Walk over it to pick it up.");
	case EGuideStep::PlacePlot: return NSLOCTEXT("Guide", "PlacePlot", "Use the hoe on cleared ground to till a field, or press B to build a plot.");
	case EGuideStep::BuySeeds: return NSLOCTEXT("Guide", "BuySeeds", "Visit the shop and buy some seeds.");
	case EGuideStep::Plant: return NSLOCTEXT("Guide", "Plant", "Hold the seeds and press Space on the tilled field to plant them.");
	case EGuideStep::Water: return NSLOCTEXT("Guide", "Water", "Hold the watering can and press Space on the seeds to water them.");
	case EGuideStep::WaitForGrowth: return NSLOCTEXT("Guide", "Wait", "Crops grow over time. Wait for them to finish growing.");
	case EGuideStep::Sell: return NSLOCTEXT("Guide", "Sell", "Harvest the ripe crop with Space, then sell it at the shop.");
	default: return NSLOCTEXT("Guide", "Finished", "You know the basics. Good luck with the farm!");
	}
}

void UFirstDayGuideComponent::BeginPlay()
{
	Super::BeginPlay();
	if (UBuildModeComponent* BuildMode = GetOwner() ? GetOwner()->FindComponentByClass<UBuildModeComponent>() : nullptr)
	{
		BuildMode->OnConfirmed.AddUniqueDynamic(this, &UFirstDayGuideComponent::OnBuildConfirmed);
	}
	// Growth happens on the grid, not through the player, so watch it for a ripe crop.
	if (UWorld* World = GetWorld())
	{
		for (TActorIterator<ATileGrid> It(World); It; ++It)
		{
			It->OnCropStageChanged.AddUniqueDynamic(this, &UFirstDayGuideComponent::OnCropStageChanged);
		}
	}
	// The pawn may begin play before it is possessed; show the banner once it has a controller.
	if (APawn* Pawn = Cast<APawn>(GetOwner()))
	{
		Pawn->ReceiveControllerChangedDelegate.AddUniqueDynamic(this, &UFirstDayGuideComponent::OnControllerChanged);
	}
	if (bShowOnStart) Restart();
}

void UFirstDayGuideComponent::OnControllerChanged(APawn* Pawn, AController* OldController, AController* NewController)
{
	if (IsGuiding()) ShowWidget();
}

void UFirstDayGuideComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	HideWidget();
	Super::EndPlay(EndPlayReason);
}

bool UFirstDayGuideComponent::Report(AActor* Actor, EGuideStep Step)
{
	UFirstDayGuideComponent* Guide = IsValid(Actor) ? Actor->FindComponentByClass<UFirstDayGuideComponent>() : nullptr;
	return Guide && Guide->ReportAction(Step);
}

bool UFirstDayGuideComponent::ReportAction(EGuideStep Step)
{
	if (!IsGuiding() || Step != CurrentStep) return false;
	UFarmAudioSubsystem::Play(this, EFarmSound::PromptComplete);
	SetStep(static_cast<EGuideStep>(static_cast<uint8>(CurrentStep) + 1));
	return true;
}

void UFirstDayGuideComponent::Skip()
{
	if (!IsGuiding()) return;
	SetStep(EGuideStep::Finished);
}

void UFirstDayGuideComponent::Restart()
{
	bStarted = true;
	ShowWidget();
	SetStep(EGuideStep::ClearTile);
}

void UFirstDayGuideComponent::RestoreStep(EGuideStep Step)
{
	bStarted = true;
	if (Step >= EGuideStep::Finished)
	{
		CurrentStep = EGuideStep::Finished;
		HideWidget();
		OnStepChanged.Broadcast(CurrentStep);
		return;
	}
	ShowWidget();
	SetStep(Step);
}

void UFirstDayGuideComponent::SetStep(EGuideStep NewStep)
{
	// The starting kit already holds seeds; don't send the player to the shop for more.
	if (NewStep == EGuideStep::BuySeeds && OwnerHasSeeds()) NewStep = EGuideStep::Plant;
	CurrentStep = NewStep;
	if (PromptWidget) PromptWidget->ShowStep(NewStep);
	OnStepChanged.Broadcast(NewStep);
	if (NewStep == EGuideStep::Finished)
	{
		// Leave the closing message up briefly; the widget removes itself.
		if (PromptWidget) PromptWidget->DismissAfter(4.0f);
		PromptWidget = nullptr;
		OnFinished.Broadcast();
	}
}

bool UFirstDayGuideComponent::OwnerHasSeeds() const
{
	const UInventoryComponent* Inventory = GetOwner() ? GetOwner()->FindComponentByClass<UInventoryComponent>() : nullptr;
	if (!Inventory) return false;
	for (const FInventoryStack& Stack : Inventory->GetSlots())
	{
		if (Stack.Item && Stack.Quantity > 0 && Stack.Item->GetItemData().ItemType == EItemType::Seed) return true;
	}
	return false;
}

void UFirstDayGuideComponent::OnCropStageChanged(FIntPoint GridPosition, EPlantType Plant, int32 Stage)
{
	if (CurrentStep != EGuideStep::WaitForGrowth) return;
	for (TActorIterator<ATileGrid> It(GetWorld()); It; ++It)
	{
		if (It->IsCropRipe(GridPosition))
		{
			ReportAction(EGuideStep::WaitForGrowth);
			return;
		}
	}
}

void UFirstDayGuideComponent::OnBuildConfirmed(const FBuildOption& Option, FIntPoint Size)
{
	if (Option.bIsPlot && Option.Tool == EBuildTool::Build) ReportAction(EGuideStep::PlacePlot);
}

void UFirstDayGuideComponent::ShowWidget()
{
	if (PromptWidget) return;
	const APawn* Pawn = Cast<APawn>(GetOwner());
	APlayerController* PC = Pawn ? Cast<APlayerController>(Pawn->GetController()) : nullptr;
	if (!PC || !PC->IsLocalController()) return;
	PromptWidget = CreateWidget<UGuidePromptWidget>(PC, UGuidePromptWidget::StaticClass());
	if (!PromptWidget) return;
	PromptWidget->ShowStep(CurrentStep);
	// Top-centre banner, under panels (ZOrder 10) so it never covers the shop or inventory.
	FGameViewportWidgetSlot ViewportSlot;
	ViewportSlot.Anchors = FAnchors(0.5f, 0.0f);
	ViewportSlot.Alignment = FVector2D(0.5f, 0.0f);
	// Tall enough for a two-line prompt; the banner itself sizes to its content.
	ViewportSlot.Offsets = FMargin(0.0f, 24.0f, 640.0f, 190.0f);
	ViewportSlot.ZOrder = 5;
	if (UGameViewportSubsystem* Viewport = UGameViewportSubsystem::Get())
	{
		Viewport->AddWidget(PromptWidget, ViewportSlot);
	}
	else
	{
		PromptWidget->AddToViewport(5);
	}
}

void UFirstDayGuideComponent::HideWidget()
{
	if (PromptWidget) PromptWidget->RemoveFromParent();
	PromptWidget = nullptr;
}
