#pragma once

#include "CoreMinimal.h"
#include "UI/FarmPanelWidget.h"
#include "Components/FirstDayGuideComponent.h"
#include "GuidePromptWidget.generated.h"

class UBorder;
class UHorizontalBox;
class UTextBlock;

// Top-of-screen banner for the first-day prompts: step counter, instruction and skip hint.
// Display only; it never takes focus or blocks clicks.
UCLASS()
class ANIMALFARM_API UGuidePromptWidget : public UFarmPanelWidget
{
	GENERATED_BODY()

public:
	void ShowStep(EGuideStep Step);

	// Removes the banner after Seconds (immediately when there is no world timer).
	void DismissAfter(float Seconds);

	FText GetHeading() const;
	FText GetPrompt() const;

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;

private:
	UPROPERTY()
	TObjectPtr<UTextBlock> HeadingText;
	UPROPERTY()
	TObjectPtr<UTextBlock> PromptText;
	UPROPERTY()
	TObjectPtr<UWidget> HintRow;
	UPROPERTY()
	TArray<TObjectPtr<UBorder>> Dots;

	EGuideStep Step = EGuideStep::ClearTile;
	FTimerHandle DismissTimer;

	void Refresh();

};
