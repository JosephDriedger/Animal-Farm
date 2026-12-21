#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Audio/FarmAudioSettings.h"
#include "Audio/FarmAudioSubsystem.h"
#include "Sound/SoundBase.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFarmAudioChannelTest, "AnimalFarm.Audio.Channels",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FFarmAudioChannelTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("Clicks are interface sounds"), (uint8)UFarmAudioSettings::GetChannel(EFarmSound::UIClick), (uint8)EFarmSoundChannel::Interface);
	TestEqual(TEXT("Prompt chime is an interface sound"), (uint8)UFarmAudioSettings::GetChannel(EFarmSound::PromptComplete), (uint8)EFarmSoundChannel::Interface);
	TestEqual(TEXT("Watering is an effect"), (uint8)UFarmAudioSettings::GetChannel(EFarmSound::Water), (uint8)EFarmSoundChannel::Effects);
	TestEqual(TEXT("Selling is an effect"), (uint8)UFarmAudioSettings::GetChannel(EFarmSound::Sell), (uint8)EFarmSoundChannel::Effects);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFarmAudioVolumeTest, "AnimalFarm.Audio.Volume",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FFarmAudioVolumeTest::RunTest(const FString& Parameters)
{
	UFarmAudioSubsystem* Audio = NewObject<UFarmAudioSubsystem>();
	TestEqual(TEXT("Channels start at full volume"), Audio->GetEffectiveVolume(EFarmSound::Plant), 1.0f);
	Audio->SetChannelVolume(EFarmSoundChannel::Effects, 0.5f);
	TestEqual(TEXT("Effects channel applies"), Audio->GetEffectiveVolume(EFarmSound::Plant), 0.5f);
	TestEqual(TEXT("Interface unaffected by effects"), Audio->GetEffectiveVolume(EFarmSound::UIClick), 1.0f);
	Audio->SetChannelVolume(EFarmSoundChannel::Master, 0.5f);
	TestEqual(TEXT("Master scales effects"), Audio->GetEffectiveVolume(EFarmSound::Plant), 0.25f);
	TestEqual(TEXT("Master scales interface"), Audio->GetEffectiveVolume(EFarmSound::UIClick), 0.5f);
	Audio->SetChannelVolume(EFarmSoundChannel::Interface, 3.0f);
	TestEqual(TEXT("Volume clamps to 1"), Audio->GetChannelVolume(EFarmSoundChannel::Interface), 1.0f);
	Audio->SetChannelVolume(EFarmSoundChannel::Interface, -1.0f);
	TestEqual(TEXT("Volume clamps to 0"), Audio->GetChannelVolume(EFarmSoundChannel::Interface), 0.0f);
	TestFalse(TEXT("No ambient without a world"), Audio->IsAmbientPlaying());

	// Gameplay code calls these from anywhere; a missing world or asset must be a no-op.
	UFarmAudioSubsystem::Play(nullptr, EFarmSound::Sell);
	UFarmAudioSubsystem::PlayAtLocation(Audio, EFarmSound::Drop, FVector::ZeroVector);
	TestNull(TEXT("No subsystem without a game world"), UFarmAudioSubsystem::Get(Audio));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFarmAudioAssetsTest, "AnimalFarm.Audio.Assets",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FFarmAudioAssetsTest::RunTest(const FString& Parameters)
{
	// Every sound gameplay asks for has an asset in Config/DefaultGame.ini, and the ambient loop loops.
	const UEnum* Sounds = StaticEnum<EFarmSound>();
	for (int32 Index = 0; Index < Sounds->NumEnums() - 1; ++Index)
	{
		const EFarmSound Sound = static_cast<EFarmSound>(Sounds->GetValueByIndex(Index));
		TestNotNull(FString::Printf(TEXT("%s has a sound"), *Sounds->GetNameStringByIndex(Index)), UFarmAudioSubsystem::GetSoundAsset(Sound));
	}

	const TSoftObjectPtr<USoundBase>& AmbientLoop = UFarmAudioSettings::Get()->AmbientLoop;
	const USoundBase* Loop = AmbientLoop.IsNull() ? nullptr : AmbientLoop.LoadSynchronous();
	if (TestNotNull(TEXT("Ambient loop is assigned"), Loop))
	{
		TestTrue(TEXT("Ambient loop loops"), Loop->IsLooping());
	}
	return true;
}

#endif
