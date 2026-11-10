// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/ItemSlot.h"

#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Components/Widget.h"
#include "Data/ItemDataAsset.h"
#include "Engine/Texture2D.h"

void UItemSlot::SetupSlot(UItemDataAsset* InItemDataAsset, int32 Quantity)
{
	Item = InItemDataAsset;
	if (!InItemDataAsset)
	{
		if (Thumbnail)
		{
			Thumbnail->SetBrushFromTexture(nullptr);
		}
		
		if (QuantityText)
		{
			QuantityText->SetText(FText::GetEmpty());
		}
		return;
	}
	
	if (QuantityText)
	{
		FText QuantityTextFormatted = FText::Format(FText::FromString(TEXT("x{0}")), FText::AsNumber(Quantity));
		QuantityText->SetText(QuantityTextFormatted);
	}
	
	if (Thumbnail)
	{
		if (InItemDataAsset->GetItemData().Icon.IsNull())
		{
			Thumbnail->SetBrushFromTexture(nullptr);
			return;
		}
		
		if (UTexture2D* LoadedTexture = InItemDataAsset->GetItemData().Icon.Get())
		{
			Thumbnail->SetBrushFromTexture(LoadedTexture);
		}
		else
		{
			UTexture2D* Texture = InItemDataAsset->GetItemData().Icon.LoadSynchronous();
			Thumbnail->SetBrushFromTexture(Texture);
		}
	}
}

void UItemSlot::SetSelected(bool bSelected)
{
	if (SelectedHighlight)
	{
		SelectedHighlight->SetVisibility(bSelected ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
}
