#include "Components/BuildModeComponent.h"

#include "Audio/FarmAudioSubsystem.h"
#include "Components/InventoryComponent.h"
#include "Data/ItemDataAsset.h"
#include "GameFramework/Actor.h"

UBuildModeComponent::UBuildModeComponent()
{
	PrimaryComponentTick.bCanEverTick = false;

	FBuildOption Farmland;
	Farmland.ID = TEXT("Farmland");
	Farmland.DisplayName = NSLOCTEXT("Build", "Farmland", "Farmland plot");
	Farmland.bIsPlot = true;
	Farmland.Size = FIntPoint(3, 3);
	FBuildOption Pen;
	Pen.ID = TEXT("AnimalPen");
	Pen.DisplayName = NSLOCTEXT("Build", "AnimalPen", "Animal pen");
	Pen.bIsPlot = true;
	Pen.Size = FIntPoint(4, 4);
	PlotOptions = { Farmland, Pen };

	FBuildOption Move;
	Move.ID = TEXT("Move");
	Move.DisplayName = NSLOCTEXT("Build", "MoveTool", "Move");
	Move.Tool = EBuildTool::Move;
	FBuildOption Remove;
	Remove.ID = TEXT("Remove");
	Remove.DisplayName = NSLOCTEXT("Build", "RemoveTool", "Remove");
	Remove.Tool = EBuildTool::Remove;
	ToolOptions = { Move, Remove };

	// Fixed footprints (#32): buildings never resize, moved or not.
	BuildingFootprints.Add(TEXT("BarnBlueprint"), FIntPoint(4, 3));
	BuildingFootprints.Add(TEXT("FeedTroughBlueprint"), FIntPoint(2, 1));
	BuildingFootprints.Add(TEXT("SprinklerBlueprint"), FIntPoint(1, 1));
	BuildingFootprints.Add(TEXT("FarmhandWorkstationBlueprint"), FIntPoint(2, 1));
}

UInventoryComponent* UBuildModeComponent::ResolveInventory() const
{
	if (Inventory) return Inventory;
	return GetOwner() ? GetOwner()->FindComponentByClass<UInventoryComponent>() : nullptr;
}

void UBuildModeComponent::SetState(EBuildModeState NewState)
{
	if (State == NewState) return;
	State = NewState;
	OnStateChanged.Broadcast(State);
}

void UBuildModeComponent::ClearSelection()
{
	Selected = FBuildOption();
	Size = FIntPoint(1, 1);
	bPlacementValid = false;
	InvalidReason = FText::GetEmpty();
	bCarrying = false;
	CarryFrom = FIntPoint::NoneValue;
}

void UBuildModeComponent::Enter()
{
	if (State == EBuildModeState::Inactive) SetState(EBuildModeState::Selecting);
}

void UBuildModeComponent::Exit()
{
	if (State == EBuildModeState::Placing) OnCancelled.Broadcast();
	ClearSelection();
	SetState(EBuildModeState::Inactive);
}

TArray<FBuildOption> UBuildModeComponent::GetAvailableOptions() const
{
	TArray<FBuildOption> Result = PlotOptions;
	if (const UInventoryComponent* Source = ResolveInventory())
	{
		TSet<UItemDataAsset*> Seen;
		for (const FInventoryStack& Stack : Source->GetSlots())
		{
			if (!Stack.Item || Seen.Contains(Stack.Item)) continue;
			const FItemData Data = Stack.Item->GetItemData();
			if (Data.ItemType != EItemType::BuildingBlueprint || Data.ItemID.IsNone()) continue;
			Seen.Add(Stack.Item);
			FBuildOption Option;
			Option.ID = Data.ItemID;
			// The menu lists what gets built, so "Barn Blueprint" reads as "Barn".
			FString Name = Data.DisplayName.ToString();
			Name.RemoveFromEnd(TEXT(" Blueprint"));
			Option.DisplayName = Name.IsEmpty() ? Data.DisplayName : FText::FromString(Name);
			Option.Blueprint = Stack.Item;
			const FIntPoint* Footprint = BuildingFootprints.Find(Data.ItemID);
			Option.Size = Footprint ? *Footprint : FIntPoint(1, 1);
			Result.Add(Option);
		}
	}
	Result.Append(ToolOptions);
	return Result;
}

FBuildOption UBuildModeComponent::FindOption(FName OptionID) const
{
	for (const FBuildOption& Option : GetAvailableOptions())
	{
		if (Option.ID == OptionID && Option.Tool == EBuildTool::Build) return Option;
	}
	FBuildOption Bare;
	Bare.ID = OptionID;
	FString Name = OptionID.ToString();
	Name.RemoveFromEnd(TEXT("Blueprint"));
	Bare.DisplayName = FText::FromString(FName::NameToDisplayString(Name, false));
	Bare.bIsPlot = OptionID == TEXT("Farmland") || OptionID == TEXT("AnimalPen");
	return Bare;
}

bool UBuildModeComponent::StartCarrying(const FBuildOption& What, FIntPoint InSize, FIntPoint From)
{
	if (State != EBuildModeState::Placing || bCarrying || Selected.Tool != EBuildTool::Move) return false;
	if (What.ID.IsNone() || InSize.X < 1 || InSize.Y < 1) return false;
	Selected = What;
	Selected.Tool = EBuildTool::Move;
	Size = InSize;
	bCarrying = true;
	CarryFrom = From;
	bPlacementValid = false;
	InvalidReason = FText::GetEmpty();
	UFarmAudioSubsystem::Play(this, EFarmSound::PickUp);
	OnPreviewChanged.Broadcast(Selected, Size);
	return true;
}

bool UBuildModeComponent::SelectOption(FName OptionID)
{
	if (State == EBuildModeState::Inactive || OptionID.IsNone()) return false;
	for (const FBuildOption& Option : GetAvailableOptions())
	{
		if (Option.ID != OptionID) continue;
		Selected = Option;
		Size = Option.bIsPlot ? Option.Size.ComponentMax(MinPlotSize).ComponentMin(MaxPlotSize) : Option.Size;
		// Nothing is valid until the placement system has checked the new spot.
		bPlacementValid = false;
		InvalidReason = FText::GetEmpty();
		SetState(EBuildModeState::Placing);
		OnPreviewChanged.Broadcast(Selected, Size);
		return true;
	}
	return false;
}

bool UBuildModeComponent::SetPlotSize(FIntPoint NewSize)
{
	// A carried plot keeps its size (#32): resizing would mean dropping or squeezing its crops.
	if (State != EBuildModeState::Placing || !Selected.bIsPlot || bCarrying) return false;
	const FIntPoint Clamped = NewSize.ComponentMax(MinPlotSize).ComponentMin(MaxPlotSize);
	if (Clamped == Size) return true;
	Size = Clamped;
	bPlacementValid = false;
	OnPreviewChanged.Broadcast(Selected, Size);
	return true;
}

void UBuildModeComponent::SetPlacementValidity(bool bValid, FText Reason)
{
	if (State != EBuildModeState::Placing) return;
	bPlacementValid = bValid;
	InvalidReason = bValid ? FText::GetEmpty() : Reason;
	// Re-broadcast state so UI bound only to state changes refreshes the confirm button.
	OnStateChanged.Broadcast(State);
}

bool UBuildModeComponent::Confirm()
{
	if (State != EBuildModeState::Placing || !bPlacementValid) return false;
	if (bCarrying)
	{
		// Listeners read GetCarryFrom, so set it down before forgetting where it came from.
		const FBuildOption Moved = Selected;
		const FIntPoint MovedSize = Size;
		UFarmAudioSubsystem::Play(this, EFarmSound::PlacePlot);
		OnConfirmed.Broadcast(Moved, MovedSize);
		ClearSelection();
		SetState(EBuildModeState::Selecting);
		return true;
	}
	if (Selected.Tool != EBuildTool::Build)
	{
		// Tools stay chosen so the player can take down one thing after another. The Move
		// tool's listener answers by calling StartCarrying.
		const FBuildOption ToolOption = Selected;
		const FIntPoint ToolSize = Size;
		bPlacementValid = false;
		if (ToolOption.Tool == EBuildTool::Remove) UFarmAudioSubsystem::Play(this, EFarmSound::ClearTile);
		OnConfirmed.Broadcast(ToolOption, ToolSize);
		return true;
	}
	const FBuildOption Placed = Selected;
	const FIntPoint PlacedSize = Size;
	ClearSelection();
	SetState(EBuildModeState::Selecting);
	UFarmAudioSubsystem::Play(this, EFarmSound::PlacePlot);
	OnConfirmed.Broadcast(Placed, PlacedSize);
	return true;
}

void UBuildModeComponent::Cancel()
{
	if (State != EBuildModeState::Placing) return;
	ClearSelection();
	OnCancelled.Broadcast();
	SetState(EBuildModeState::Selecting);
}
