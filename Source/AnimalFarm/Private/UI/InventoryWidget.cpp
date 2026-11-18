#include "UI/InventoryWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Character/PlayerCharacter.h"
#include "Components/Border.h"
#include "Components/Image.h"
#include "Components/InventoryComponent.h"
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

void UInventorySlotButton::Setup(UInventoryComponent* InInventory, int32 InIndex, UInventoryComponent* InTransferTarget)
{
	Inventory = InInventory;
	Index = InIndex;
	TransferTarget = InTransferTarget;
	OnClicked.AddUniqueDynamic(this, &UInventorySlotButton::Select);
	USizeBox* Size = NewObject<USizeBox>(this);
	Size->SetWidthOverride(140.0f);
	Size->SetHeightOverride(90.0f);
	UVerticalBox* Content = NewObject<UVerticalBox>(this);
	Icon = NewObject<UImage>(this);
	Icon->SetDesiredSizeOverride(FVector2D(36.0f, 36.0f));
	Content->AddChildToVerticalBox(Icon)->SetHorizontalAlignment(HAlign_Left);
	Label = NewObject<UTextBlock>(this);
	Label->SetAutoWrapText(true);
	FSlateFontInfo Font = Label->GetFont();
	Font.Size = 12;
	Label->SetFont(Font);
	Content->AddChildToVerticalBox(Label);
	Size->SetContent(Content);
	SetContent(Size);
	Refresh();
}

void UInventorySlotButton::Refresh()
{
	if (!Inventory || !Label || !Icon) return;
	const FInventoryStack Stack = Inventory->GetSlot(Index);
	const bool bHeld = Inventory->GetSelectedSlot() == Index;
	SetBackgroundColor(bHeld ? FLinearColor(0.25f, 0.65f, 0.3f) : FLinearColor(0.12f, 0.15f, 0.18f));
	if (!Stack.Item)
	{
		Label->SetText(FText::Format(NSLOCTEXT("Inventory", "Empty", "{0} · Empty"), FText::AsNumber(Index + 1)));
		Icon->SetBrushFromTexture(nullptr);
		Icon->SetVisibility(ESlateVisibility::Hidden);
		SetToolTipText(FText::GetEmpty());
		return;
	}
	const FItemData Data = Stack.Item->GetItemData();
	Label->SetText(FText::Format(NSLOCTEXT("Inventory", "Stack", "{0} · {1}\nx{2}{3}"),
		FText::AsNumber(Index + 1), Data.DisplayName, FText::AsNumber(Stack.Quantity),
		bHeld ? NSLOCTEXT("Inventory", "Held", " · Held") : FText::GetEmpty()));
	Icon->SetBrushFromTexture(Data.Icon.LoadSynchronous());
	Icon->SetVisibility(ESlateVisibility::HitTestInvisible);
	SetToolTipText(Data.Description);
}

void UInventorySlotButton::Select()
{
	if (!Inventory) return;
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
	UBorder* Background = WidgetTree->ConstructWidget<UBorder>();
	Background->SetBrushColor(FLinearColor(0.025f, 0.04f, 0.045f, 0.98f));
	Background->SetPadding(FMargin(20.0f));
	UVerticalBox* Content = WidgetTree->ConstructWidget<UVerticalBox>();
	UTextBlock* TitleText = WidgetTree->ConstructWidget<UTextBlock>();
	TitleText->SetText(!Title.IsEmpty() ? Title
		: NSLOCTEXT("Inventory", "Title", "Inventory\nClick an item to hold · G: drop one · I / Esc: close"));
	Content->AddChildToVerticalBox(TitleText);
	UScrollBox* Scroll = WidgetTree->ConstructWidget<UScrollBox>();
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
