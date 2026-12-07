#include "Core/FarmGameUserSettings.h"

#include "Audio/FarmAudioSubsystem.h"
#include "Engine/Engine.h"

UFarmGameUserSettings::UFarmGameUserSettings()
{
}

UFarmGameUserSettings* UFarmGameUserSettings::GetFarmSettings()
{
	return GEngine ? Cast<UFarmGameUserSettings>(GEngine->GetGameUserSettings()) : nullptr;
}

float* UFarmGameUserSettings::FindVolume(EFarmSoundChannel Channel)
{
	switch (Channel)
	{
	case EFarmSoundChannel::Master: return &MasterVolume;
	case EFarmSoundChannel::Effects: return &EffectsVolume;
	case EFarmSoundChannel::Interface: return &InterfaceVolume;
	case EFarmSoundChannel::Ambient: return &AmbientVolume;
	default: return nullptr;
	}
}

float UFarmGameUserSettings::GetVolume(EFarmSoundChannel Channel) const
{
	const float* Volume = const_cast<UFarmGameUserSettings*>(this)->FindVolume(Channel);
	return Volume ? *Volume : 1.0f;
}

void UFarmGameUserSettings::SetVolume(EFarmSoundChannel Channel, float Volume)
{
	if (float* Target = FindVolume(Channel)) *Target = FMath::Clamp(Volume, 0.0f, 1.0f);
}

void UFarmGameUserSettings::ApplyAudio(const UObject* WorldContext) const
{
	UFarmAudioSubsystem* Audio = UFarmAudioSubsystem::Get(WorldContext);
	if (!Audio) return;
	for (const EFarmSoundChannel Channel : { EFarmSoundChannel::Master, EFarmSoundChannel::Effects, EFarmSoundChannel::Interface, EFarmSoundChannel::Ambient })
	{
		Audio->SetChannelVolume(Channel, GetVolume(Channel));
	}
}

void UFarmGameUserSettings::SetToDefaults()
{
	Super::SetToDefaults();
	// Literal defaults: the class default object also loads the saved values from config.
	MasterVolume = 1.0f;
	EffectsVolume = 1.0f;
	InterfaceVolume = 1.0f;
	AmbientVolume = 0.8f;
}
