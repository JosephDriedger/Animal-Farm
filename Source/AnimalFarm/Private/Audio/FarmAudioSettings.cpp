#include "Audio/FarmAudioSettings.h"

UFarmAudioSettings::UFarmAudioSettings()
{
	SectionName = TEXT("FarmAudio");
}

EFarmSoundChannel UFarmAudioSettings::GetChannel(EFarmSound Sound)
{
	switch (Sound)
	{
	case EFarmSound::UIClick:
	case EFarmSound::UIOpen:
	case EFarmSound::UIClose:
	case EFarmSound::UIError:
	case EFarmSound::PromptComplete:
		return EFarmSoundChannel::Interface;
	default:
		return EFarmSoundChannel::Effects;
	}
}
