#pragma once

#include "CoreMinimal.h"
#include "UI/FarmPanelWidget.h"
#include "Components/Button.h"
#include "Components/BuildModeComponent.h"
#include "BuildModeWidget.generated.h"

class UBuildModeWidget;
class UTextBlock;
class UVerticalBox;

UENUM()
enum class EBuildAction : uint8
{
	Select,
	Wider,
	Narrower,
	Longer,
	Shorter,
	Confirm,
	Cancel,
	Close
};

UCLASS()
class ANIMALFARM_API UBuildActionButton : public UButton
{
	GENERATED_BODY()

public:
	void Setup(UBuildModeWidget* InOwner, EBuildAction InAction, const FText& Label, FName InOptionID = NAME_None, const FText& Detail = FText::GetEmpty());
	EBuildAction GetAction() const { return Action; }
	FName GetOptionID() const { return OptionID; }

private:
	UPROPERTY()
	TObjectPtr<UBuildModeWidget> OwnerWidget;
	EBuildAction Action = EBuildAction::Select;
	FName OptionID;

	UFUNCTION()
	void Run();
};

// Side panel for build mode. Lists plots and unlocked buildings, sizes plots, and confirms or
// cancels the placement shown by the preview. The player can still move while it's open.
UCLASS()
class ANIMALFARM_API UBuildModeWidget : public UFarmPanelWidget
{
	GENERATED_BODY()

public:
	void SetBuildMode(UBuildModeComponent* InBuildMode) { BuildMode = InBuildMode; }
	void RunAction(EBuildAction Action, FName OptionID);

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual FReply NativeOnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override;

private:
	UPROPERTY()
	TObjectPtr<UBuildModeComponent> BuildMode;
	UPROPERTY()
	TObjectPtr<UVerticalBox> Body;

	UFUNCTION()
	void Refresh();
	UFUNCTION()
	void OnStateChanged(EBuildModeState NewState);
	UFUNCTION()
	void OnPreviewChanged(const FBuildOption& Option, FIntPoint Size);

	UBuildActionButton* AddButton(UPanelWidget* Parent, EBuildAction Action, const FText& Label, bool bEnabled = true, FName OptionID = NAME_None, const FText& Detail = FText::GetEmpty());
	void AddSizeStepper(const FText& Label, int32 Value, EBuildAction Less, EBuildAction More, bool bCanLess, bool bCanMore);
	UTextBlock* AddText(UPanelWidget* Parent, const FText& Text, int32 FontSize = 13);
};
