#include "UI/InventoryWidget.h"

#include "Audio/FarmAudioSubsystem.h"
#include "Blueprint/WidgetTree.h"
#include "Character/PlayerCharacter.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/Image.h"
#include "Components/InventoryComponent.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/ScrollBox.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/UniformGridPanel.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Data/ItemDataAsset.h"
#include "Framework/Application/SlateApplication.h"
#include "Input/Reply.h"
#include "InputCoreTypes.h"
#include "UI/FarmUIStyle.h"

void UInventorySlotButton::Setup(UInventoryComponent* InInventory, int32 InIndex, UInventoryComponent* InTransferTarget,
	const FVector2D& SlotSize)
{
	Inventory = InInventory;
	Index = InIndex;
	TransferTarget = InTransferTarget;
	OnClicked.AddUniqueDynamic(this, &UInventorySlotButton::Select);
	USizeBox* Size = NewObject<USizeBox>(this);
	Size->SetWidthOverride(SlotSize.X);
	Size->SetHeightOverride(SlotSize.Y);
	// Slot number top-left, icon in the middle, name along the bottom, count bottom-right.
	UOverlay* Layers = NewObject<UOverlay>(this);
	NumberLabel = NewObject<UTextBlock>(this);
	FarmUI::SetFont(NumberLabel, 10.0f, true, FarmUI::Colors::Muted);
	UOverlaySlot* NumberSlot = Layers->AddChildToOverlay(NumberLabel);
	NumberSlot->SetHorizontalAlignment(HAlign_Left);
	NumberSlot->SetVerticalAlignment(VAlign_Top);

	Icon = NewObject<UImage>(this);
	const float IconSize = FMath::Min(60.0f, SlotSize.Y * 0.55f);
	Icon->SetDesiredSizeOverride(FVector2D(IconSize, IconSize));
	UOverlaySlot* IconSlot = Layers->AddChildToOverlay(Icon);
	IconSlot->SetHorizontalAlignment(HAlign_Center);
	IconSlot->SetVerticalAlignment(VAlign_Center);
	IconSlot->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 18.0f));

	Label = NewObject<UTextBlock>(this);
	FarmUI::SetFont(Label, 11.0f, true);
	Label->SetJustification(ETextJustify::Center);
	// A fixed width keeps names inside the slot; Refresh shortens long ones.
	USizeBox* LabelWidth = NewObject<USizeBox>(this);
	LabelWidth->SetWidthOverride(SlotSize.X - 16.0f);
	MaxNameLength = FMath::Max(4, FMath::FloorToInt((SlotSize.X - 16.0f) / 9.0f));
	LabelWidth->SetClipping(EWidgetClipping::ClipToBounds);
	LabelWidth->SetContent(Label);
	UOverlaySlot* LabelSlot = Layers->AddChildToOverlay(LabelWidth);
	LabelSlot->SetHorizontalAlignment(HAlign_Fill);
	LabelSlot->SetVerticalAlignment(VAlign_Bottom);

	CountLabel = NewObject<UTextBlock>(this);
	FarmUI::SetFont(CountLabel, 12.0f, true, FarmUI::Colors::Text);
	// A cream halo keeps the count readable over the icon.
	CountLabel->SetShadowOffset(FVector2D(1.0f, 1.0f));
	CountLabel->SetShadowColorAndOpacity(FarmUI::Colors::CardHover);
	UOverlaySlot* CountSlot = Layers->AddChildToOverlay(CountLabel);
	CountSlot->SetHorizontalAlignment(HAlign_Right);
	CountSlot->SetVerticalAlignment(VAlign_Top);

	Size->SetContent(Layers);
	SetContent(Size);
	Refresh();
}

void UInventorySlotButton::Refresh()
{
	if (!Inventory || !Label || !Icon) return;
	const FInventoryStack Stack = Inventory->GetSlot(Index);
	const bool bHeld = Inventory->GetSelectedSlot() == Index;
	FarmUI::StyleButton(this, bHeld ? FarmUI::EButtonKind::SlotActive : FarmUI::EButtonKind::Slot);
	if (NumberLabel) NumberLabel->SetText(bShowNumber ? FText::AsNumber(Index + 1) : FText::GetEmpty());
	// While a stack is carried, the slot it came from shows what is left behind.
	const UInventoryWidget* Owner = Panel.Get();
	const int32 Shown = Stack.Quantity - (Owner ? Owner->GetLifted(Index) : 0);
	Icon->SetRenderOpacity(Stack.Item && Shown <= 0 ? 0.3f : 1.0f);
	if (!Stack.Item)
	{
		Label->SetText(FText::GetEmpty());
		if (CountLabel) CountLabel->SetText(FText::GetEmpty());
		Icon->SetBrushFromTexture(nullptr);
		Icon->SetVisibility(ESlateVisibility::Hidden);
		SetToolTipText(FText::GetEmpty());
		return;
	}
	const FItemData Data = Stack.Item->GetItemData();
	// Slots are narrow: shorten long names by hand (Slate ellipsis ignores centred text).
	FString Name = Data.DisplayName.ToString();
	if (Name.Len() > MaxNameLength) Name = Name.Left(MaxNameLength - 1).TrimEnd() + TEXT("…");
	Label->SetText(FText::FromString(Name));
	Label->SetColorAndOpacity(FSlateColor(FarmUI::Colors::Text));
	if (CountLabel)
	{
		CountLabel->SetText(Shown > 1 ? FText::Format(NSLOCTEXT("Inventory", "Count", "×{0}"), FText::AsNumber(Shown)) : FText::GetEmpty());
	}
	UTexture2D* Texture = Data.Icon.LoadSynchronous();
	Icon->SetBrushFromTexture(Texture);
	Icon->SetVisibility(Texture ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden);
	// Full name in the tooltip, since the slot may shorten it. None while carrying a stack, so the
	// tooltip doesn't cover it.
	if (Owner && Owner->IsCarrying())
	{
		SetToolTipText(FText::GetEmpty());
		return;
	}
	SetToolTipText(FText::Format(NSLOCTEXT("Inventory", "Tip", "{0}{1}\n{2}"), Data.DisplayName,
		bHeld ? NSLOCTEXT("Inventory", "HeldTag", " (held)") : FText::GetEmpty(), Data.Description));
}

void UInventorySlotButton::Select()
{
	if (!Inventory) return;
	if (UInventoryWidget* Owner = Panel.Get())
	{
		const bool bShift = FSlateApplication::IsInitialized() && FSlateApplication::Get().GetModifierKeys().IsShiftDown();
		Owner->ClickSlot(Index, false, bShift);
		return;
	}
	UFarmAudioSubsystem::Play(this, EFarmSound::UIClick);
	if (TransferTarget)
	{
		const bool bSingle = FSlateApplication::IsInitialized() && FSlateApplication::Get().GetModifierKeys().IsShiftDown();
		Inventory->TransferTo(TransferTarget, Index, bSingle ? 1 : Inventory->GetSlot(Index).Quantity);
		return;
	}
	Inventory->SelectSlot(Index);
}

void UInventoryWidget::SetInventory(UInventoryComponent* InInventory)
{
	Inventory = InInventory;
}

TSharedRef<SWidget> UInventoryWidget::RebuildWidget()
{
	if (!WidgetTree) WidgetTree = NewObject<UWidgetTree>(this);
	Buttons.Reset();
	UBorder* Background = FarmUI::MakePanel(WidgetTree);
	UVerticalBox* Content = WidgetTree->ConstructWidget<UVerticalBox>();
	if (!Subtitle.IsEmpty())
	{
		UTextBlock* SubtitleText = FarmUI::MakeText(WidgetTree, Subtitle, 12.0f, false, FarmUI::Colors::Muted);
		SubtitleText->SetJustification(ETextJustify::Center);
		Content->AddChildToVerticalBox(SubtitleText)->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 10.0f));
	}
	const int32 Capacity = Inventory ? Inventory->GetCapacity() : 0;
	if (IsPlayerLayout())
	{
		// The bag above, then the hotbar row: the same eight slots as the bar on screen.
		const int32 Wide = UInventoryComponent::HotbarSize;
		const FVector2D SlotSize(96.0f, 92.0f);
		const int32 HotbarEnd = FMath::Min(Wide, Capacity);
		Content->AddChildToVerticalBox(FarmUI::MakeText(WidgetTree, NSLOCTEXT("Inventory", "BagLabel", "Bag"), 13.0f, true, FarmUI::Colors::Muted))
			->SetPadding(FMargin(4.0f, 0.0f, 0.0f, 2.0f));
		UScrollBox* Scroll = WidgetTree->ConstructWidget<UScrollBox>();
		FarmUI::StyleScrollBox(Scroll);
		Grid = MakeGrid(HotbarEnd, Capacity, Wide, SlotSize, false);
		Scroll->AddChild(Grid);
		Content->AddChildToVerticalBox(Scroll)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		Content->AddChildToVerticalBox(FarmUI::MakeText(WidgetTree, NSLOCTEXT("Inventory", "HotbarLabel", "Hotbar"), 13.0f, true, FarmUI::Colors::Muted))
			->SetPadding(FMargin(4.0f, 10.0f, 0.0f, 2.0f));
		Content->AddChildToVerticalBox(MakeGrid(0, HotbarEnd, Wide, SlotSize, true));
	}
	else
	{
		UScrollBox* Scroll = WidgetTree->ConstructWidget<UScrollBox>();
		FarmUI::StyleScrollBox(Scroll);
		Grid = MakeGrid(0, Capacity, Columns, FVector2D(124.0f, 104.0f), true);
		Scroll->AddChild(Grid);
		Content->AddChildToVerticalBox(Scroll)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	}
	if (Subtitle.IsEmpty())
	{
		Content->AddChildToVerticalBox(FarmUI::MakeHintBar(WidgetTree, {
			{ NSLOCTEXT("Inventory", "ClickKey", "Click"), NSLOCTEXT("Inventory", "ClickAction", "Move") },
			{ NSLOCTEXT("Inventory", "RightKey", "Right-click"), NSLOCTEXT("Inventory", "RightAction", "Split") },
			{ NSLOCTEXT("Inventory", "ShiftKey", "Shift-click"), NSLOCTEXT("Inventory", "ShiftAction", "Quick move") },
			{ NSLOCTEXT("Inventory", "NumberKey", "1-8"), NSLOCTEXT("Inventory", "NumberAction", "To hotbar") },
			{ NSLOCTEXT("Inventory", "DropKey", "G"), NSLOCTEXT("Inventory", "DropAction", "Drop") },
			{ NSLOCTEXT("Inventory", "CloseKey", "Esc"), NSLOCTEXT("Inventory", "CloseAction", "Close") } }))
			->SetPadding(FMargin(0.0f, 12.0f, 0.0f, 0.0f));
	}
	Background->SetContent(Content);
	UWidget* Panel = FarmUI::AddTitleRibbon(WidgetTree, Background, !Title.IsEmpty() ? Title : NSLOCTEXT("Inventory", "Title", "Inventory"));

	// The carried stack follows the mouse on a layer above the panel.
	UOverlay* Root = WidgetTree->ConstructWidget<UOverlay>();
	UOverlaySlot* PanelSlot = Root->AddChildToOverlay(Panel);
	PanelSlot->SetHorizontalAlignment(HAlign_Fill);
	PanelSlot->SetVerticalAlignment(VAlign_Fill);
	CarryLayer = WidgetTree->ConstructWidget<UCanvasPanel>();
	CarryLayer->SetVisibility(ESlateVisibility::HitTestInvisible);
	UOverlaySlot* LayerSlot = Root->AddChildToOverlay(CarryLayer);
	LayerSlot->SetHorizontalAlignment(HAlign_Fill);
	LayerSlot->SetVerticalAlignment(VAlign_Fill);
	UOverlay* Carried = WidgetTree->ConstructWidget<UOverlay>();
	CarryIcon = WidgetTree->ConstructWidget<UImage>();
	CarryIcon->SetDesiredSizeOverride(FVector2D(56.0f, 56.0f));
	Carried->AddChildToOverlay(CarryIcon);
	CarryCount = FarmUI::MakeText(WidgetTree, FText::GetEmpty(), 13.0f, true, FarmUI::Colors::Text);
	CarryCount->SetShadowOffset(FVector2D(1.0f, 1.0f));
	CarryCount->SetShadowColorAndOpacity(FarmUI::Colors::CardHover);
	UOverlaySlot* CountSlot = Carried->AddChildToOverlay(CarryCount);
	CountSlot->SetHorizontalAlignment(HAlign_Right);
	CountSlot->SetVerticalAlignment(VAlign_Bottom);
	UCanvasPanelSlot* CarriedSlot = CarryLayer->AddChildToCanvas(Carried);
	CarriedSlot->SetAutoSize(true);
	CarryVisual = Carried;
	CarryVisual->SetVisibility(ESlateVisibility::Collapsed);
	WidgetTree->RootWidget = Root;
	return Super::RebuildWidget();
}

UUniformGridPanel* UInventoryWidget::MakeGrid(int32 First, int32 Last, int32 GridColumns, const FVector2D& SlotSize, bool bNumbers)
{
	UUniformGridPanel* Panel = WidgetTree->ConstructWidget<UUniformGridPanel>();
	Panel->SetSlotPadding(FMargin(4.0f));
	for (int32 Index = First; Index < Last; ++Index)
	{
		UInventorySlotButton* Button = WidgetTree->ConstructWidget<UInventorySlotButton>();
		if (IsPlayerLayout()) Button->SetPanel(this);
		Button->Setup(Inventory, Index, TransferTarget, SlotSize);
		Button->SetShowNumber(bNumbers);
		const int32 Cell = Index - First;
		Panel->AddChildToUniformGrid(Button, Cell / GridColumns, Cell % GridColumns);
		Buttons.Add(Button);
	}
	return Panel;
}

int32 UInventoryWidget::GetCarryQuantity() const
{
	return IsCarrying() && Inventory ? FMath::Min(CarryQuantity, Inventory->GetSlot(CarrySlot).Quantity) : 0;
}

void UInventoryWidget::ClickSlot(int32 SlotIndex, bool bRightClick, bool bShift)
{
	if (!Inventory) return;
	CarryQuantity = GetCarryQuantity();
	if (CarryQuantity <= 0) CarrySlot = INDEX_NONE;
	const FInventoryStack Stack = Inventory->GetSlot(SlotIndex);
	if (!IsCarrying())
	{
		if (!Stack.Item) return;
		if (bShift && !bRightClick)
		{
			if (Inventory->QuickMove(SlotIndex) > 0) UFarmAudioSubsystem::Play(this, EFarmSound::UIClick);
			return;
		}
		CarrySlot = SlotIndex;
		// Right-click takes the bigger half.
		CarryQuantity = bRightClick ? (Stack.Quantity + 1) / 2 : Stack.Quantity;
		UFarmAudioSubsystem::Play(this, EFarmSound::UIClick);
		Refresh();
		return;
	}
	if (SlotIndex == CarrySlot)
	{
		// Back where it came from: all of it, or one unit at a time with right-click.
		CarryQuantity = bRightClick ? CarryQuantity - 1 : 0;
		if (CarryQuantity <= 0) CarrySlot = INDEX_NONE;
		UFarmAudioSubsystem::Play(this, EFarmSound::UIClick);
		Refresh();
		return;
	}
	UItemDataAsset* Carried = Inventory->GetSlot(CarrySlot).Item;
	const int32 Moved = Inventory->MoveSlot(CarrySlot, SlotIndex, bRightClick ? 1 : CarryQuantity);
	if (Moved <= 0) return;
	UFarmAudioSubsystem::Play(this, EFarmSound::UIClick);
	// A swap leaves a different item behind; either way, the carry ends once nothing is left.
	const FInventoryStack Left = Inventory->GetSlot(CarrySlot);
	CarryQuantity = Left.Item == Carried ? FMath::Min(CarryQuantity - Moved, Left.Quantity) : 0;
	if (CarryQuantity <= 0) CarrySlot = INDEX_NONE;
	Refresh();
}

bool UInventoryWidget::SendToHotbar(int32 SlotIndex, int32 HotbarIndex)
{
	if (!Inventory || !Inventory->SwapWithHotbar(SlotIndex, HotbarIndex)) return false;
	CancelCarry();
	UFarmAudioSubsystem::Play(this, EFarmSound::UIClick);
	return true;
}

void UInventoryWidget::CancelCarry()
{
	if (!IsCarrying()) return;
	CarrySlot = INDEX_NONE;
	CarryQuantity = 0;
	Refresh();
}

UInventorySlotButton* UInventoryWidget::HoveredSlot() const
{
	for (UInventorySlotButton* Button : Buttons)
	{
		if (Button && Button->IsHovered()) return Button;
	}
	return nullptr;
}

void UInventoryWidget::RefreshCarry()
{
	if (!CarryVisual) return;
	const FInventoryStack Stack = Inventory ? Inventory->GetSlot(CarrySlot) : FInventoryStack();
	if (!IsCarrying() || !Stack.Item)
	{
		CarryVisual->SetVisibility(ESlateVisibility::Collapsed);
		return;
	}
	CarryIcon->SetBrushFromTexture(Stack.Item->GetItemData().Icon.LoadSynchronous());
	CarryIcon->SetDesiredSizeOverride(FVector2D(56.0f, 56.0f));
	CarryCount->SetText(CarryQuantity > 1 ? FText::Format(NSLOCTEXT("Inventory", "Count", "×{0}"), FText::AsNumber(CarryQuantity)) : FText::GetEmpty());
	CarryVisual->SetVisibility(ESlateVisibility::HitTestInvisible);
}

void UInventoryWidget::NativeTick(const FGeometry& Geometry, float DeltaTime)
{
	Super::NativeTick(Geometry, DeltaTime);
	if (!IsCarrying() || !CarryVisual || !FSlateApplication::IsInitialized()) return;
	// Just below and right of the pointer, so the slot under it stays visible.
	const FVector2D Local = Geometry.AbsoluteToLocal(FSlateApplication::Get().GetCursorPos());
	if (UCanvasPanelSlot* CarriedSlot = Cast<UCanvasPanelSlot>(CarryVisual->Slot)) CarriedSlot->SetPosition(Local + FVector2D(6.0f, 6.0f));
}

FReply UInventoryWidget::NativeOnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event)
{
	// Slot buttons take left clicks themselves; right clicks, and clicks between slots, land here.
	if (IsPlayerLayout() && Event.GetEffectingButton() == EKeys::RightMouseButton)
	{
		if (UInventorySlotButton* Over = HoveredSlot())
		{
			ClickSlot(Over->GetIndex(), true, false);
			return FReply::Handled();
		}
	}
	if (IsCarrying() && (Event.GetEffectingButton() == EKeys::LeftMouseButton || Event.GetEffectingButton() == EKeys::RightMouseButton))
	{
		CancelCarry();
		return FReply::Handled();
	}
	return Super::NativeOnMouseButtonDown(Geometry, Event);
}

void UInventoryWidget::NativeConstruct()
{
	Super::NativeConstruct();
	SetIsFocusable(true);
	if (Inventory)
	{
		Inventory->OnInventoryUpdated.AddUniqueDynamic(this, &UInventoryWidget::Refresh);
		Inventory->OnHeldItemChanged.AddUniqueDynamic(this, &UInventoryWidget::RefreshHeld);
	}
	Refresh();
}

void UInventoryWidget::NativeDestruct()
{
	if (Inventory)
	{
		Inventory->OnInventoryUpdated.RemoveDynamic(this, &UInventoryWidget::Refresh);
		Inventory->OnHeldItemChanged.RemoveDynamic(this, &UInventoryWidget::RefreshHeld);
	}
	Super::NativeDestruct();
}

void UInventoryWidget::Refresh()
{
	// The carried stack is only marked, not taken out: if its slot changed under it (an item used
	// up or dropped), carry no more than is still there.
	if (IsCarrying())
	{
		const int32 There = Inventory ? Inventory->GetSlot(CarrySlot).Quantity : 0;
		CarryQuantity = FMath::Min(CarryQuantity, There);
		if (CarryQuantity <= 0) { CarrySlot = INDEX_NONE; CarryQuantity = 0; }
	}
	for (UInventorySlotButton* Button : Buttons) Button->Refresh();
	RefreshCarry();
}

void UInventoryWidget::RefreshHeld(int32 SlotIndex, UItemDataAsset* Item, int32 Quantity)
{
	Refresh();
}

FReply UInventoryWidget::NativeOnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event)
{
	if (Event.GetKey() == EKeys::I || Event.GetKey() == EKeys::Escape)
	{
		if (APlayerCharacter* Player = Cast<APlayerCharacter>(GetOwningPlayerPawn())) Player->ToggleInventory();
		return FReply::Handled();
	}
	if (Event.GetKey() == EKeys::G)
	{
		// One from the slot under the pointer, or from the hand.
		UInventorySlotButton* Over = IsPlayerLayout() ? HoveredSlot() : nullptr;
		if (Inventory && Over && Inventory->GetSlot(Over->GetIndex()).Item) Inventory->DropItem(Over->GetIndex(), 1);
		else if (Inventory) Inventory->DropHeldItem();
		return FReply::Handled();
	}
	if (IsPlayerLayout())
	{
		static const FKey NumberKeys[] = { EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four, EKeys::Five, EKeys::Six, EKeys::Seven, EKeys::Eight };
		for (int32 Hotbar = 0; Hotbar < UE_ARRAY_COUNT(NumberKeys); ++Hotbar)
		{
			if (Event.GetKey() != NumberKeys[Hotbar]) continue;
			if (UInventorySlotButton* Over = HoveredSlot()) SendToHotbar(Over->GetIndex(), Hotbar);
			return FReply::Handled();
		}
	}
	return Super::NativeOnKeyDown(Geometry, Event);
}
