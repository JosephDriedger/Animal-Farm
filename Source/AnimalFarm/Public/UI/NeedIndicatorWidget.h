#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "NeedIndicatorWidget.generated.h"

class UBorder;
class UTextBlock;

// Small floating badge: "Wool Ready" (gold) when there is something to collect, otherwise
// "Needs Water" (blue), "Needs Food" (orange), both, or a green "Cared For". Native, so no
// widget Blueprint is required.
UCLASS()
class ANIMALFARM_API UNeedIndicatorWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void ShowNeeds(bool bNeedsWater, bool bNeedsFood);
	// A product waiting to be collected. Shown over any need.
	void ShowReady(bool bInReady, const FText& InProductName);
	FText GetLabel() const;
	FLinearColor GetBadgeColor() const;

	static const FLinearColor WaterColor;
	static const FLinearColor FoodColor;
	static const FLinearColor CaredForColor;
	static const FLinearColor ReadyColor;

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;

private:
	UPROPERTY()
	TObjectPtr<UBorder> Badge;
	UPROPERTY()
	TObjectPtr<UTextBlock> Label;

	bool bWater = false;
	bool bFood = false;
	bool bReady = false;
	FText ProductName;

	void Apply();
};
