#pragma once

#include "CoreMinimal.h"
#include "UI/FarmPanelWidget.h"
#include "Components/FarmMilestonesComponent.h"
#include "FarmJournalWidget.generated.h"

class UProgressBar;
class UTextBlock;
class UVerticalBox;

// The farm journal (J): the farm's rank and how close the next one is, then one row per kind of
// milestone with its medals, the next goal, progress toward it and what it pays.
UCLASS()
class ANIMALFARM_API UFarmJournalWidget : public UFarmPanelWidget
{
	GENERATED_BODY()

public:
	void SetMilestones(UFarmMilestonesComponent* InMilestones);

	int32 GetRowCount() const;
	FText GetRankText() const;

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual FReply NativeOnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override;

private:
	UPROPERTY()
	TObjectPtr<UFarmMilestonesComponent> Milestones;

	UPROPERTY()
	TObjectPtr<UTextBlock> RankLabel;

	UPROPERTY()
	TObjectPtr<UTextBlock> RankDetail;

	UPROPERTY()
	TObjectPtr<UTextBlock> CountLabel;

	UPROPERTY()
	TObjectPtr<UProgressBar> RankMeter;

	UPROPERTY()
	TObjectPtr<UVerticalBox> Rows;

	UFUNCTION()
	void Refresh();

	void AddRow(EFarmStat Stat);
};
