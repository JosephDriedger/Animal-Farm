// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "ItemSlot.generated.h"

class UTextBlock;
class UImage;
class UWidget;
class UItemDataAsset;

/**
 * 
 */
UCLASS()
class ANIMALFARM_API UItemSlot : public UUserWidget
{
	GENERATED_BODY()
	
public:
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item Slot")
	TObjectPtr<UItemDataAsset> Item;
	
	UFUNCTION(BlueprintCallable, Category = "UI")
	void SetupSlot(UItemDataAsset* InItemDataAsset, int32 Quantity);

	// Shows/hides this slot's "held item" highlight.
	UFUNCTION(BlueprintCallable, Category = "UI")
	void SetSelected(bool bSelected);

protected:

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> Thumbnail;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> QuantityText;

	// Optional widget (e.g. a border/image) shown while this slot holds the equipped item.
	// Not required to exist in the widget blueprint - SetSelected no-ops if it isn't bound.
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> SelectedHighlight;


};
