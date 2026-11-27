#include "UI/InventoryWidget.h"

#include "Audio/FarmAudioSubsystem.h"
#include "Blueprint/WidgetTree.h"
#include "Character/PlayerCharacter.h"
#include "Components/Border.h"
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

void UInventorySlotButton::Setup(UInventoryComponent* InInventory, int32 InIndex, UInventoryComponent* InTransferTarget)
{
	Inventory = InInventory;
	Index = InIndex;
	TransferTarget = InTransferTarget;
	OnClicked.AddUniqueDynamic(this, &UInventorySlotButton::Select);
	USizeBox* Size = NewObject<USizeBox>(this);
	Size->SetWidthOverride(124.0f);
	Size->SetHeightOverride(104.0f);
	// Slot number top-left, icon in the middle, name along the bottom, count bottom-right.
	UOverlay* Layers = NewObject<UOverlay>(this);
	NumberLabel = NewObject<UTextBlock>(this);
	FarmUI::SetFont(NumberLabel, 10.0f, true, FarmUI::Colors::Muted);
	UOverlaySlot* NumberSlot = Layers->AddChildToOverlay(NumberLabel);
	NumberSlot->SetHorizontalAlignment(HAlign_Left);
	NumberSlot->SetVerticalAlignment(VAlign_Top);

	Icon = NewObject<UImage>(this);
	Icon->SetDesiredSizeOverride(FVector2D(44.0f, 44.0f));
	UOverlaySlot* IconSlot = Layers->AddChildToOverlay(Icon);
	IconSlot->SetHorizontalAlignment(HAlign_Center);
	IconSlot->SetVerticalAlignment(VAlign_Center);
	IconSlot->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 16.0f));

	Label = NewObject<UTextBlock>(this);
	FarmUI::SetFont(Label, 12.0f, true);
	Label->SetJustification(ETextJustify::Center);
	// A fixed width keeps names inside the slot; Refresh shortens long ones.
	USizeBox* LabelWidth = NewObject<USizeBox>(this);
	LabelWidth->SetWidthOverride(120.0f);
	LabelWidth->SetClipping(EWidgetClipping::ClipToBounds);
	LabelWidth->SetContent(Label);
	UOverlaySlot* LabelSlot = Layers->AddChildToOverlay(LabelWidth);
	LabelSlot->SetHorizontalAlignment(HAlign_Fill);
	LabelSlot->SetVerticalAlignment(VAlign_Bottom);

	CountLabel = NewObject<UTextBlock>(this);
	FarmUI::SetFont(CountLabel, 12.0f, true, FarmUI::Colors::Gold);
	CountLabel->SetShadowOffset(FVector2D(1.0f, 1.0f));
	CountLabel->SetShadowColorAndOpacity(FLinearColor(0.0f, 0.0f, 0.0f, 0.8f));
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
	if (NumberLabel) NumberLabel->SetText(FText::AsNumber(Index + 1));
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
	if (Name.Len() > 13) Name = Name.Left(11).TrimEnd() + TEXT("…");
	Label->SetText(FText::FromString(Name));
	Label->SetColorAndOpacity(FSlateColor(bHeld ? FarmUI::Colors::Good : FarmUI::Colors::Text));
	if (CountLabel)
	{
		CountLabel->SetText(Stack.Quantity > 1 ? FText::Format(NSLOCTEXT("Inventory", "Count", "×{0}"), FText::AsNumber(Stack.Quantity)) : FText::GetEmpty());
	}
	UTexture2D* Texture = Data.Icon.LoadSynchronous();
	Icon->SetBrushFromTexture(Texture);
	Icon->SetVisibility(Texture ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden);
	// Full name in the tooltip, since the slot may shorten it.
	SetToolTipText(FText::Format(NSLOCTEXT("Inventory", "Tip", "{0}{1}\n{2}"), Data.DisplayName,
		bHeld ? NSLOCTEXT("Inventory", "HeldTag", " (held)") : FText::GetEmpty(), Data.Description));
}

void UInventorySlotButton::Select()
{
	if (!Inventory) return;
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
	Content->AddChildToVerticalBox(FarmUI::MakeText(WidgetTree, !Title.IsEmpty() ? Title : NSLOCTEXT("Inventory", "Title", "Inventory"), 24.0f, true));
	if (!Subtitle.IsEmpty())
	{
		Content->AddChildToVerticalBox(FarmUI::MakeText(WidgetTree, Subtitle, 12.0f, false, FarmUI::Colors::Muted));
	}
	Content->AddChildToVerticalBox(FarmUI::MakeDivider(WidgetTree))->SetPadding(FMargin(0.0f, 10.0f, 0.0f, 10.0f));
	UScrollBox* Scroll = WidgetTree->ConstructWidget<UScrollBox>();
	Scroll->SetScrollbarThickness(FVector2D(6.0f, 6.0f));
	Grid = WidgetTree->ConstructWidget<UUniformGridPanel>();
	Grid->SetSlotPadding(FMargin(4.0f));
	if (Inventory)
	{
		for (int32 Index = 0; Index < Inventory->GetCapacity(); ++Index)
		{
			UInventorySlotButton* Button = WidgetTree->ConstructWidget<UInventorySlotButton>();
			Button->Setup(Inventory, Index, TransferTarget);
			Grid->AddChildToUniformGrid(Button, Index / Columns, Index % Columns);
			Buttons.Add(Button);
		}
	}
	Scroll->AddChild(Grid);
	Content->AddChildToVerticalBox(Scroll)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	if (Subtitle.IsEmpty())
	{
		Content->AddChildToVerticalBox(FarmUI::MakeHintBar(WidgetTree, {
			{ NSLOCTEXT("Inventory", "ClickKey", "Click"), NSLOCTEXT("Inventory", "ClickAction", "Hold item") },
			{ NSLOCTEXT("Inventory", "DropKey", "G"), NSLOCTEXT("Inventory", "DropAction", "Drop one") },
			{ NSLOCTEXT("Inventory", "CloseKey", "I / Esc"), NSLOCTEXT("Inventory", "CloseAction", "Close") } }))
			->SetPadding(FMargin(0.0f, 12.0f, 0.0f, 0.0f));
	}
	Background->SetContent(Content);
	WidgetTree->RootWidget = Background;
	return Super::RebuildWidget();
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
	for (UInventorySlotButton* Button : Buttons) Button->Refresh();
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
		if (Inventory) Inventory->DropHeldItem();
		return FReply::Handled();
	}
	return Super::NativeOnKeyDown(Geometry, Event);
}
