#pragma once

#include "CoreMinimal.h"
#include "Data/ItemDataAsset.h"
#include "ItemCatalog.generated.h"

// Load DA_ItemCatalog to keep all starter definitions available to shops and inventory.
UCLASS(BlueprintType)
class ANIMALFARM_API UItemCatalog : public UDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Items")
	TArray<TObjectPtr<UItemDataAsset>> Items;

	UFUNCTION(BlueprintPure, Category = "Items")
	UItemDataAsset* FindItem(FName ItemID) const;

	UFUNCTION(BlueprintPure, Category = "Items")
	TArray<UItemDataAsset*> GetItemsByType(EItemType ItemType) const;

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif
};
