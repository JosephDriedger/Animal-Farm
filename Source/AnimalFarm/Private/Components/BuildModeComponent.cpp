#include "Components/BuildModeComponent.h"

#include "Audio/FarmAudioSubsystem.h"
#include "Components/InventoryComponent.h"
#include "Data/ItemCatalog.h"
#include "Data/ItemDataAsset.h"
#include "Engine/DataTable.h"
#include "GameFramework/Actor.h"
#include "UObject/ConstructorHelpers.h"

namespace BuildCosts
{
	const FName Wood(TEXT("Wood"));
	const FName Stone(TEXT("Stone"));
}

UBuildModeComponent::UBuildModeComponent()
{
	PrimaryComponentTick.bCanEverTick = false;

	FBuildOption Farmland;
	Farmland.ID = TEXT("Farmland");
	Farmland.DisplayName = NSLOCTEXT("Build", "Farmland", "Farmland Plot");
	Farmland.bIsPlot = true;
	Farmland.Size = FIntPoint(3, 3);
	FBuildOption Pen;
	Pen.ID = TEXT("AnimalPen");
	Pen.DisplayName = NSLOCTEXT("Build", "AnimalPen", "Animal Pen");
	Pen.bIsPlot = true;
	Pen.Size = FIntPoint(4, 4);
	PlotOptions = { Farmland, Pen };

	// Roads are dragged out like plots; decorations have a fixed size. Neither needs a blueprint.
	auto Decor = [this](const TCHAR* ID, const FText& Name, FIntPoint Footprint, bool bRoad)
	{
		FBuildOption Option;
		Option.ID = ID;
		Option.DisplayName = Name;
		Option.Size = Footprint;
		Option.bIsPlot = bRoad;
		Option.bDecoration = true;
		DecorOptions.Add(Option);
	};
	Decor(TEXT("CobblestoneRoad"), NSLOCTEXT("Build", "CobblestoneRoad", "Cobblestone Road"), FIntPoint(1, 3), true);
	Decor(TEXT("GravelPath"), NSLOCTEXT("Build", "GravelPath", "Gravel Path"), FIntPoint(1, 3), true);
	Decor(TEXT("DecorLantern"), NSLOCTEXT("Build", "Lantern", "Lantern"), FIntPoint(1, 1), false);
	Decor(TEXT("DecorBench"), NSLOCTEXT("Build", "Bench", "Bench"), FIntPoint(1, 1), false);
	Decor(TEXT("DecorHedge"), NSLOCTEXT("Build", "Hedge", "Hedge"), FIntPoint(1, 1), false);
	Decor(TEXT("DecorTree"), NSLOCTEXT("Build", "Tree", "Tree"), FIntPoint(1, 1), false);
	Decor(TEXT("DecorRock"), NSLOCTEXT("Build", "Rock", "Boulder"), FIntPoint(1, 1), false);
	Decor(TEXT("DecorWell"), NSLOCTEXT("Build", "Well", "Well"), FIntPoint(1, 1), false);
	Decor(TEXT("DecorFountain"), NSLOCTEXT("Build", "Fountain", "Fountain"), FIntPoint(2, 2), false);
	Decor(TEXT("DecorChickenCoop"), NSLOCTEXT("Build", "ChickenCoop", "Chicken Coop"), FIntPoint(2, 2), false);
	Decor(TEXT("DecorWaterTower"), NSLOCTEXT("Build", "WaterTower", "Water Tower"), FIntPoint(2, 2), false);
	Decor(TEXT("DecorSilo"), NSLOCTEXT("Build", "Silo", "Silo"), FIntPoint(2, 2), false);
	Decor(TEXT("DecorWindPump"), NSLOCTEXT("Build", "WindPump", "Wind Pump"), FIntPoint(2, 2), false);
	Decor(TEXT("DecorShed"), NSLOCTEXT("Build", "Shed", "Shed"), FIntPoint(3, 3), false);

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
	BuildingFootprints.Add(TEXT("WarehouseBlueprint"), FIntPoint(5, 4));
	BuildingFootprints.Add(TEXT("ShippingCartBlueprint"), FIntPoint(2, 1));
	BuildingFootprints.Add(TEXT("MillBlueprint"), FIntPoint(2, 2));
	BuildingFootprints.Add(TEXT("CheesePressBlueprint"), FIntPoint(1, 1));
	BuildingFootprints.Add(TEXT("LoomBlueprint"), FIntPoint(2, 1));
	BuildingFootprints.Add(TEXT("FeedTroughBlueprint"), FIntPoint(2, 1));
	BuildingFootprints.Add(TEXT("SprinklerBlueprint"), FIntPoint(1, 1));
	BuildingFootprints.Add(TEXT("FarmhandWorkstationBlueprint"), FIntPoint(2, 1));
	BuildingFootprints.Add(TEXT("GreenhouseBlueprint"), FIntPoint(4, 3));

	static ConstructorHelpers::FObjectFinder<UDataTable> DefaultCosts(TEXT("/Game/_Main/Data/DT_BuildCosts.DT_BuildCosts"));
	if (DefaultCosts.Succeeded()) CostTable = DefaultCosts.Object;
	static ConstructorHelpers::FObjectFinder<UItemCatalog> DefaultCatalog(TEXT("/Game/_Main/Data/Items/DA_ItemCatalog.DA_ItemCatalog"));
	if (DefaultCatalog.Succeeded()) ItemCatalog = DefaultCatalog.Object;
}

FBuildCost UBuildModeComponent::GetCostFor(FName OptionID, FIntPoint InSize) const
{
	const FBuildCostRow* Row = CostTable ? CostTable->FindRow<FBuildCostRow>(OptionID, TEXT("UBuildModeComponent::GetCostFor"), false) : nullptr;
	return Row ? Row->CostFor(InSize) : FBuildCost();
}

FBuildCost UBuildModeComponent::GetCost(const FBuildOption& Option, FIntPoint InSize) const
{
	return Option.Tool == EBuildTool::Build ? GetCostFor(Option.ID, InSize) : FBuildCost();
}

UItemDataAsset* UBuildModeComponent::FindMaterial(FName ItemID) const
{
	return ItemCatalog ? ItemCatalog->FindItem(ItemID) : nullptr;
}

FText UBuildModeComponent::DescribeCost(const FBuildCost& Cost)
{
	if (Cost.IsFree()) return NSLOCTEXT("Build", "Free", "Free");
	if (Cost.Stone <= 0) return FText::Format(NSLOCTEXT("Build", "CostWood", "{0} wood"), FText::AsNumber(Cost.Wood));
	if (Cost.Wood <= 0) return FText::Format(NSLOCTEXT("Build", "CostStone", "{0} stone"), FText::AsNumber(Cost.Stone));
	return FText::Format(NSLOCTEXT("Build", "CostBoth", "{0} wood, {1} stone"), FText::AsNumber(Cost.Wood), FText::AsNumber(Cost.Stone));
}

bool UBuildModeComponent::CanAfford(const FBuildOption& Option, FIntPoint InSize, FText& OutReason) const
{
	OutReason = FText::GetEmpty();
	const FBuildCost Cost = GetCost(Option, InSize);
	if (Cost.IsFree()) return true;
	const UInventoryComponent* Source = ResolveInventory();
	UItemDataAsset* Wood = FindMaterial(BuildCosts::Wood);
	UItemDataAsset* Stone = FindMaterial(BuildCosts::Stone);
	const int32 MissingWood = FMath::Max(Cost.Wood - (Source && Wood ? Source->GetQuantity(Wood) : 0), 0);
	const int32 MissingStone = FMath::Max(Cost.Stone - (Source && Stone ? Source->GetQuantity(Stone) : 0), 0);
	if (MissingWood <= 0 && MissingStone <= 0) return true;
	FBuildCost Missing;
	Missing.Wood = MissingWood;
	Missing.Stone = MissingStone;
	OutReason = FText::Format(NSLOCTEXT("Build", "NeedMore", "Needs {0} more: clear land or buy them at the shop"), DescribeCost(Missing));
	return false;
}

bool UBuildModeComponent::Pay(const FBuildOption& Option, FIntPoint InSize)
{
	FText Reason;
	if (!CanAfford(Option, InSize, Reason)) return false;
	const FBuildCost Cost = GetCost(Option, InSize);
	UInventoryComponent* Source = ResolveInventory();
	if (Cost.Wood > 0) Source->RemoveItems(FindMaterial(BuildCosts::Wood), Cost.Wood);
	if (Cost.Stone > 0) Source->RemoveItems(FindMaterial(BuildCosts::Stone), Cost.Stone);
	return true;
}

FBuildCost UBuildModeComponent::Refund(FName OptionID, FIntPoint InSize)
{
	FBuildCost Left = GetCostFor(OptionID, InSize);
	UInventoryComponent* Target = ResolveInventory();
	if (!Target) return Left;
	if (UItemDataAsset* Wood = FindMaterial(BuildCosts::Wood); Wood && Left.Wood > 0) Left.Wood -= Target->AddItems(Wood, Left.Wood);
	if (UItemDataAsset* Stone = FindMaterial(BuildCosts::Stone); Stone && Left.Stone > 0) Left.Stone -= Target->AddItems(Stone, Left.Stone);
	return Left;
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
	Result.Append(DecorOptions);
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
	auto Listed = [OptionID](const FBuildOption& Option) { return Option.ID == OptionID && Option.bIsPlot; };
	Bare.bIsPlot = PlotOptions.ContainsByPredicate(Listed) || DecorOptions.ContainsByPredicate(Listed);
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
	FText CostReason;
	if (!CanAfford(Selected, Size, CostReason)) return false;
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
