#pragma once

#include "CoreMinimal.h"
#include "UI/FarmMenuWidget.h"
#include "Components/Button.h"
#include "SettingsWidget.generated.h"

class USettingsWidget;
class UFarmGameUserSettings;
class UPanelWidget;
class UProgressBar;
class UTextBlock;
class UVerticalBox;

UENUM()
enum class ESettingRow : uint8
{
	MasterVolume,
	EffectsVolume,
	InterfaceVolume,
	AmbientVolume,
	Quality,
	WindowMode,
	Resolution,
	FrameRateLimit,
	VSync,
	ResetDefaults,
	Close
};

UCLASS()
class ANIMALFARM_API USettingsButton : public UButton
{
	GENERATED_BODY()

public:
	void Setup(USettingsWidget* InOwner, ESettingRow InRow, int32 InDelta, const FText& Label);

private:
	UPROPERTY()
	TObjectPtr<USettingsWidget> OwnerWidget;
	ESettingRow Row = ESettingRow::Close;
	int32 Delta = 0;

	UFUNCTION()
	void Run();
};

// Settings menu: audio channel volumes, graphics (quality, window mode, resolution, frame
// cap, VSync) and a controls reference. Changes apply immediately and are saved on close.
UCLASS()
class ANIMALFARM_API USettingsWidget : public UFarmMenuWidget
{
	GENERATED_BODY()

public:
	virtual EFarmMenu MenuId() const override { return EFarmMenu::Settings; }

	// Defaults to the engine's settings object. Tests pass their own.
	void SetSettings(UFarmGameUserSettings* InSettings) { Settings = InSettings; }

	// Off: edit values only, without applying graphics or saving to disk (tests).
	bool bLiveSettings = true;

	// Steps a row one option forward (+1) or back (-1). Action rows ignore Delta.
	void ChangeSetting(ESettingRow Row, int32 Delta);

	FText GetValueText(ESettingRow Row) const;

	static constexpr float VolumeStep = 0.1f;

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual FReply NativeOnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override;

private:
	UPROPERTY()
	TObjectPtr<UFarmGameUserSettings> Settings;
	UPROPERTY()
	TObjectPtr<UVerticalBox> Body;
	UPROPERTY()
	TMap<ESettingRow, TObjectPtr<UTextBlock>> ValueLabels;
	UPROPERTY()
	TMap<ESettingRow, TObjectPtr<UProgressBar>> Meters;

	TArray<FIntPoint> Resolutions;

	UFarmGameUserSettings* ResolveSettings();
	void Refresh();
	UPanelWidget* AddSection(const FText& Title);
	void AddStepper(UPanelWidget* Section, ESettingRow Row, const FText& Label);
	void AddControls();
	void ApplyGraphics();
	void Close();
};
