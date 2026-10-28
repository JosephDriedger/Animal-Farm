#include "Data/ItemCatalog.h"

UItemDataAsset* UItemCatalog::FindItem(FName ItemID) const
{
	if (ItemID.IsNone()) return nullptr;
	for (UItemDataAsset* Item : Items)
	{
		if (Item && Item->GetItemData().ItemID == ItemID) return Item;
	}
	return nullptr;
}

TArray<UItemDataAsset*> UItemCatalog::GetItemsByType(EItemType ItemType) const
{
	TArray<UItemDataAsset*> Result;
	for (UItemDataAsset* Item : Items)
	{
		if (Item && Item->GetItemData().ItemType == ItemType) Result.Add(Item);
	}
	return Result;
}

#if WITH_EDITOR
#include "Misc/DataValidation.h"

EDataValidationResult UItemCatalog::IsDataValid(FDataValidationContext& Context) const
{
	bool bValid = !Items.IsEmpty();
	if (!bValid) Context.AddError(NSLOCTEXT("ItemCatalog", "Empty", "Item catalog must contain definitions."));
	TSet<FName> IDs;
	for (UItemDataAsset* Item : Items)
	{
		if (!Item)
		{
			Context.AddError(NSLOCTEXT("ItemCatalog", "NullItem", "Item catalog contains an empty reference."));
			bValid = false;
			continue;
		}
		bValid &= Item->IsDataValid(Context) == EDataValidationResult::Valid;
		const FName ID = Item->GetItemData().ItemID;
		if (IDs.Contains(ID))
		{
			Context.AddError(FText::Format(NSLOCTEXT("ItemCatalog", "Duplicate", "Duplicate item ID: {0}"), FText::FromName(ID)));
			bValid = false;
		}
		IDs.Add(ID);
	}
	return bValid ? EDataValidationResult::Valid : EDataValidationResult::Invalid;
}
#endif
