// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Engine/DataTable.h"
#include "ItemDataAsset.generated.h"

class UTexture2D;

UENUM(BlueprintType)
enum class EItemType : uint8
{
	Seed UMETA(DisplayName = "Seed"),
	AnimalCrate UMETA(DisplayName = "Animal Crate"),
	Tool UMETA(DisplayName = "Tool"),
	BuildingMaterial UMETA(DisplayName = "Building Material"),
	Crop UMETA(DisplayName = "Crop"),
	GrownAnimal UMETA(DisplayName = "Grown Animal"),
	AnimalProduct UMETA(DisplayName = "Animal Product"),
	BuildingBlueprint UMETA(DisplayName = "Building Blueprint"),
	// Made from crops or animal products by a building, like flour from the mill. Sold, not eaten.
	Goods UMETA(DisplayName = "Goods")
};

USTRUCT(BlueprintType)
struct ANIMALFARM_API FItemData : public FTableRowBase
{
	GENERATED_BODY()
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName ItemID;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText DisplayName;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText Description;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	EItemType ItemType = EItemType::Seed;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TSoftObjectPtr<UTexture2D> Icon;

	// Prices are whole currency units per item. Zero permits free items.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Economy", meta = (ClampMin = "0", UIMin = "0"))
	int32 BuyPrice = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Economy", meta = (ClampMin = "0", UIMin = "0"))
	int32 SellPrice = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Inventory", meta = (ClampMin = "1", UIMin = "1"))
	int32 MaxStackSize = 1;

	// Progression (#50): the shop sells this only once the player has cleared this many tiles
	// and earned this much from sales in total. Zero means no requirement.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Progression", meta = (ClampMin = "0", UIMin = "0"))
	int32 UnlockTilesCleared = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Progression", meta = (ClampMin = "0", UIMin = "0"))
	int32 UnlockMoneyEarned = 0;

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif
};

UCLASS()
class ANIMALFARM_API UItemDataAsset : public UPrimaryDataAsset
{
	GENERATED_BODY()
	
public:
	// Farm items reference DT_Items so prices, icons, and stack limits have one source.
	// An empty handle falls back to the standalone ItemData below.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	FDataTableRowHandle ItemRow;

	UFUNCTION(BlueprintPure, Category = "Item")
	FItemData GetItemData() const;

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	FItemData ItemData;

	// Model shown when the item lies on the ground. Empty shows a plain cube.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	TObjectPtr<class UStaticMesh> WorldMesh;
};
