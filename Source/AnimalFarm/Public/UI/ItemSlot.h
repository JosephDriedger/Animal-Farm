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

	// Shows or hides the held-item highlight.
	UFUNCTION(BlueprintCallable, Category = "UI")
	void SetSelected(bool bSelected);

protected:

	// Optional: add any widget named SelectedHighlight (border/image) to WBP_ItemSlot.
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> SelectedHighlight;
	
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> Thumbnail;
	
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> QuantityText;
	
	
};
