#include "Interactable/FarmToolTarget.h"

#include "Data/ItemDataAsset.h"

EFarmToolAction FarmTools::ActionForItem(const UItemDataAsset* Item)
{
	if (!Item) return EFarmToolAction::Harvest;

	const FItemData Data = Item->GetItemData();
	switch (Data.ItemType)
	{
	case EItemType::Tool:
		if (Data.ItemID == FName(TEXT("Hoe"))) return EFarmToolAction::Clear;
		if (Data.ItemID == FName(TEXT("WateringCan"))) return EFarmToolAction::Water;
		return EFarmToolAction::None;
	case EItemType::Seed: return EFarmToolAction::Plant;
	case EItemType::AnimalCrate:
	case EItemType::GrownAnimal: return EFarmToolAction::PlaceAnimal;
	case EItemType::Crop: return EFarmToolAction::Feed;
	default: return EFarmToolAction::None;
	}
}

bool FarmTools::ConsumesItem(EFarmToolAction Action)
{
	return Action == EFarmToolAction::Plant || Action == EFarmToolAction::Feed
		|| Action == EFarmToolAction::PlaceAnimal;
}
