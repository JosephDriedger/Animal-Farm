// Fill out your copyright notice in the Description page of Project Settings.


#include "Data/ItemDataAsset.h"

FItemData UItemDataAsset::GetItemData() const
{
	if (!ItemRow.IsNull())
	{
		if (const FItemData* Row = ItemRow.GetRow<FItemData>(TEXT("ItemDataAsset")))
		{
			return *Row;
		}
		// A broken catalog reference must not silently turn into a different item.
		return FItemData();
	}
	return ItemData;
}

#if WITH_EDITOR
#include "Misc/DataValidation.h"

EDataValidationResult UItemDataAsset::IsDataValid(FDataValidationContext& Context) const
{
	if ((ItemRow.DataTable || !ItemRow.RowName.IsNone()) &&
		(!ItemRow.DataTable || !ItemRow.DataTable->FindRow<FItemData>(ItemRow.RowName, TEXT("ValidateItem"), false)))
	{
		Context.AddError(NSLOCTEXT("ItemData", "InvalidRow", "Item row must reference an existing ItemData table row."));
		return EDataValidationResult::Invalid;
	}
	return GetItemData().IsDataValid(Context);
}

EDataValidationResult FItemData::IsDataValid(FDataValidationContext& Context) const
{
	bool bValid = true;
	if (ItemID.IsNone())
	{
		Context.AddError(NSLOCTEXT("ItemData", "MissingID", "Item ID must not be empty."));
		bValid = false;
	}
	if (BuyPrice < 0 || SellPrice < 0)
	{
		Context.AddError(NSLOCTEXT("ItemData", "NegativePrice", "Buy and sell prices must be non-negative."));
		bValid = false;
	}
	if (MaxStackSize < 1)
	{
		Context.AddError(NSLOCTEXT("ItemData", "InvalidStackSize", "Max stack size must be at least one."));
		bValid = false;
	}
	if (UnlockTilesCleared < 0 || UnlockMoneyEarned < 0)
	{
		Context.AddError(NSLOCTEXT("ItemData", "NegativeUnlock", "Unlock requirements must be non-negative."));
		bValid = false;
	}
	if (DisplayName.IsEmpty())
	{
		Context.AddError(NSLOCTEXT("ItemData", "MissingName", "Display name must not be empty."));
		bValid = false;
	}
	if (Icon.IsNull())
	{
		Context.AddError(NSLOCTEXT("ItemData", "MissingIcon", "Item icon must be assigned."));
		bValid = false;
	}
	return bValid ? EDataValidationResult::Valid : EDataValidationResult::Invalid;
}
#endif
