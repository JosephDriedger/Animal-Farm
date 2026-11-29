#pragma once

#include "CoreMinimal.h"
#include "UI/FarmMenuWidget.h"
#include "ConfirmWidget.generated.h"

class UVerticalBox;

// Yes/no prompt, shown in front of the screen that asked for it. Used for the choices that
// throw work away: quitting, overwriting a slot, deleting a save and loading over a farm in
// progress. The action itself lives on the menu system, so it still runs once this screen has
// gone.
UCLASS()
class ANIMALFARM_API UFarmConfirmWidget : public UFarmMenuWidget
{
	GENERATED_BODY()

public:
	virtual EFarmMenu MenuId() const override { return EFarmMenu::Confirm; }

	// Set before the widget is built: the rows are made when it takes its Slate widget.
	void Configure(const FText& InTitle, const FText& InQuestion, const FText& InAcceptLabel, bool bInDanger);

	virtual void OnEntryClicked(int32 Command) override;

	// The answer, for tests. bAnswered stays false until one of the two entries is run.
	bool bAnswered = false;
	bool bAccepted = false;

	static constexpr int32 AcceptCommand = 0;
	static constexpr int32 CancelCommand = 1;

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;

private:
	FText Title;
	FText Question;
	FText AcceptLabel;
	bool bDanger = false;
};
