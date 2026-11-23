#include "UI/StorageWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Character/PlayerCharacter.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/InventoryComponent.h"
#include "Components/StorageComponent.h"
#include "InputCoreTypes.h"
#include "UI/InventoryWidget.h"

void UStorageWidget::SetInventories(UInventoryComponent* InPlayerInventory, UStorageComponent* InStorage)
{
	PlayerInventory = InPlayerInventory;
	Storage = InStorage;
}

TSharedRef<SWidget> UStorageWidget::RebuildWidget()
{
	if (!WidgetTree) WidgetTree = NewObject<UWidgetTree>(this);
	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>();

	PlayerPanel = WidgetTree->ConstructWidget<UInventoryWidget>(UInventoryWidget::StaticClass());
	PlayerPanel->SetInventory(PlayerInventory);
	PlayerPanel->SetTransferTarget(Storage);
	PlayerPanel->SetColumns(4);
	PlayerPanel->SetTitle(NSLOCTEXT("Storage", "PlayerTitle", "Inventory"));
	PlayerPanel->SetSubtitle(NSLOCTEXT("Storage", "PlayerHint", "Click to store a stack · Shift-click stores one"));
	Row->AddChildToHorizontalBox(PlayerPanel)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));

	StoragePanel = WidgetTree->ConstructWidget<UInventoryWidget>(UInventoryWidget::StaticClass());
	StoragePanel->SetInventory(Storage);
	StoragePanel->SetTransferTarget(PlayerInventory);
	StoragePanel->SetColumns(4);
	StoragePanel->SetTitle(Storage ? Storage->StorageName : NSLOCTEXT("Storage", "StorageTitle", "Storage"));
	StoragePanel->SetSubtitle(NSLOCTEXT("Storage", "StorageHint", "Click to take a stack · Shift-click takes one · Esc closes"));
	UHorizontalBoxSlot* StorageSlot = Row->AddChildToHorizontalBox(StoragePanel);
	StorageSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	StorageSlot->SetPadding(FMargin(12.0f, 0.0f, 0.0f, 0.0f));

	WidgetTree->RootWidget = Row;
	return Super::RebuildWidget();
}

void UStorageWidget::NativeConstruct()
{
	Super::NativeConstruct();
	SetIsFocusable(true);
}

FReply UStorageWidget::NativeOnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event)
{
	if (Event.GetKey() == EKeys::I || Event.GetKey() == EKeys::Escape)
	{
		if (APlayerCharacter* Player = Cast<APlayerCharacter>(GetOwningPlayerPawn())) Player->ToggleInventory();
		return FReply::Handled();
	}
	return Super::NativeOnKeyDown(Geometry, Event);
}
