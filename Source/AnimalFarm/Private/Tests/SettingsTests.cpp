#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Core/FarmGameUserSettings.h"
#include "UI/SettingsWidget.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFarmSettingsVolumeTest, "AnimalFarm.Settings.Volumes",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FFarmSettingsVolumeTest::RunTest(const FString& Parameters)
{
	UFarmGameUserSettings* Settings = NewObject<UFarmGameUserSettings>();
	Settings->SetToDefaults();
	TestEqual(TEXT("Master defaults to full"), Settings->GetVolume(EFarmSoundChannel::Master), 1.0f);
	TestEqual(TEXT("Ambient defaults lower"), Settings->GetVolume(EFarmSoundChannel::Ambient), 0.8f);
	Settings->SetVolume(EFarmSoundChannel::Effects, 1.5f);
	TestEqual(TEXT("Clamped high"), Settings->GetVolume(EFarmSoundChannel::Effects), 1.0f);
	Settings->SetVolume(EFarmSoundChannel::Effects, -0.5f);
	TestEqual(TEXT("Clamped low"), Settings->GetVolume(EFarmSoundChannel::Effects), 0.0f);
	Settings->SetToDefaults();
	TestEqual(TEXT("Reset restores volume"), Settings->GetVolume(EFarmSoundChannel::Effects), 1.0f);
	Settings->ApplyAudio(nullptr);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFarmSettingsMenuTest, "AnimalFarm.Settings.Menu",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FFarmSettingsMenuTest::RunTest(const FString& Parameters)
{
	UFarmGameUserSettings* Settings = NewObject<UFarmGameUserSettings>();
	Settings->SetToDefaults();
	USettingsWidget* Menu = NewObject<USettingsWidget>();
	Menu->SetSettings(Settings);
	Menu->bLiveSettings = false;
	Menu->Initialize();
	TSharedRef<SWidget> SlateWidget = Menu->TakeWidget();

	TestEqual(TEXT("Master shown as percent"), Menu->GetValueText(ESettingRow::MasterVolume).ToString(), FString(TEXT("100%")));
	Menu->ChangeSetting(ESettingRow::MasterVolume, -1);
	Menu->ChangeSetting(ESettingRow::MasterVolume, -1);
	TestEqual(TEXT("Steps down 10% at a time"), Menu->GetValueText(ESettingRow::MasterVolume).ToString(), FString(TEXT("80%")));
	Menu->ChangeSetting(ESettingRow::MasterVolume, 1);
	Menu->ChangeSetting(ESettingRow::MasterVolume, 1);
	Menu->ChangeSetting(ESettingRow::MasterVolume, 1);
	TestEqual(TEXT("Stops at 100%"), Settings->GetVolume(EFarmSoundChannel::Master), 1.0f);
	for (int32 Step = 0; Step < 12; ++Step) Menu->ChangeSetting(ESettingRow::AmbientVolume, -1);
	TestEqual(TEXT("Stops at 0%"), Menu->GetValueText(ESettingRow::AmbientVolume).ToString(), FString(TEXT("0%")));

	Settings->SetFrameRateLimit(60.0f);
	Menu->ChangeSetting(ESettingRow::FrameRateLimit, 1);
	TestEqual(TEXT("Frame cap steps up"), Menu->GetValueText(ESettingRow::FrameRateLimit).ToString(), FString(TEXT("120 fps")));
	Settings->SetFrameRateLimit(144.0f);
	Menu->ChangeSetting(ESettingRow::FrameRateLimit, 1);
	TestEqual(TEXT("Then unlimited"), Menu->GetValueText(ESettingRow::FrameRateLimit).ToString(), FString(TEXT("Unlimited")));

	const bool bVSync = Settings->IsVSyncEnabled();
	Menu->ChangeSetting(ESettingRow::VSync, 1);
	TestNotEqual(TEXT("VSync toggles"), Settings->IsVSyncEnabled(), bVSync);

	Settings->SetOverallScalabilityLevel(3);
	TestEqual(TEXT("Quality label"), Menu->GetValueText(ESettingRow::Quality).ToString(), FString(TEXT("Epic")));
	Menu->ChangeSetting(ESettingRow::Quality, 1);
	TestEqual(TEXT("Quality steps up"), Settings->GetOverallScalabilityLevel(), 4);
	Menu->ChangeSetting(ESettingRow::Quality, 1);
	TestEqual(TEXT("Quality wraps to Low"), Settings->GetOverallScalabilityLevel(), 0);

	Settings->SetFullscreenMode(EWindowMode::Windowed);
	Menu->ChangeSetting(ESettingRow::WindowMode, -1);
	TestEqual(TEXT("Window mode steps back"), Menu->GetValueText(ESettingRow::WindowMode).ToString(), FString(TEXT("Borderless window")));

	Menu->ChangeSetting(ESettingRow::ResetDefaults, 0);
	TestEqual(TEXT("Reset restores volumes"), Settings->GetVolume(EFarmSoundChannel::Ambient), 0.8f);
	Menu->ReleaseSlateResources(true);
	return true;
}

#endif
