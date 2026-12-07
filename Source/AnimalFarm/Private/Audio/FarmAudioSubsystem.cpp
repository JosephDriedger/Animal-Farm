#include "Audio/FarmAudioSubsystem.h"

#include "Components/AudioComponent.h"
#include "Core/FarmGameUserSettings.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"

UFarmAudioSubsystem* UFarmAudioSubsystem::Get(const UObject* WorldContext)
{
	if (!WorldContext || !GEngine) return nullptr;
	const UWorld* World = GEngine->GetWorldFromContextObject(WorldContext, EGetWorldErrorMode::ReturnNull);
	return World ? World->GetSubsystem<UFarmAudioSubsystem>() : nullptr;
}

bool UFarmAudioSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	// Game and PIE worlds only; editor preview worlds stay silent.
	const UWorld* World = Cast<UWorld>(Outer);
	return World && World->IsGameWorld() && Super::ShouldCreateSubsystem(Outer);
}

void UFarmAudioSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	// Use the player's saved volumes from the settings menu.
	if (const UFarmGameUserSettings* Settings = UFarmGameUserSettings::GetFarmSettings()) Settings->ApplyAudio(&InWorld);
	StartAmbient();
}

void UFarmAudioSubsystem::Deinitialize()
{
	if (AmbientComponent) AmbientComponent->Stop();
	AmbientComponent = nullptr;
	Super::Deinitialize();
}

USoundBase* UFarmAudioSubsystem::GetSoundAsset(EFarmSound Sound)
{
	const TSoftObjectPtr<USoundBase>* Entry = UFarmAudioSettings::Get()->Sounds.Find(Sound);
	return Entry && !Entry->IsNull() ? Entry->LoadSynchronous() : nullptr;
}

void UFarmAudioSubsystem::Play(const UObject* WorldContext, EFarmSound Sound)
{
	UFarmAudioSubsystem* Audio = Get(WorldContext);
	USoundBase* Asset = Audio ? GetSoundAsset(Sound) : nullptr;
	const float Volume = Audio ? Audio->GetEffectiveVolume(Sound) : 0.0f;
	if (Asset && Volume > 0.0f) UGameplayStatics::PlaySound2D(Audio->GetWorld(), Asset, Volume);
}

void UFarmAudioSubsystem::PlayAtLocation(const UObject* WorldContext, EFarmSound Sound, FVector Location)
{
	UFarmAudioSubsystem* Audio = Get(WorldContext);
	USoundBase* Asset = Audio ? GetSoundAsset(Sound) : nullptr;
	const float Volume = Audio ? Audio->GetEffectiveVolume(Sound) : 0.0f;
	if (Asset && Volume > 0.0f) UGameplayStatics::PlaySoundAtLocation(Audio->GetWorld(), Asset, Location, Volume);
}

void UFarmAudioSubsystem::StartAmbient()
{
	if (IsAmbientPlaying()) return;
	const UFarmAudioSettings* Settings = UFarmAudioSettings::Get();
	USoundBase* Loop = Settings->AmbientLoop.IsNull() ? nullptr : Settings->AmbientLoop.LoadSynchronous();
	if (!Loop) return;
	if (!AmbientComponent)
	{
		AmbientComponent = UGameplayStatics::CreateSound2D(GetWorld(), Loop, 1.0f, 1.0f, 0.0f, nullptr, false, false);
		if (!AmbientComponent) return;
	}
	AmbientComponent->SetVolumeMultiplier(GetAmbientVolume());
	AmbientComponent->FadeIn(Settings->AmbientFadeInSeconds);
}

void UFarmAudioSubsystem::StopAmbient(float FadeOutSeconds)
{
	if (AmbientComponent) AmbientComponent->FadeOut(FMath::Max(0.0f, FadeOutSeconds), 0.0f);
}

bool UFarmAudioSubsystem::IsAmbientPlaying() const
{
	return AmbientComponent && AmbientComponent->IsPlaying();
}

void UFarmAudioSubsystem::SetChannelVolume(EFarmSoundChannel Channel, float Volume)
{
	ChannelVolumes.Add(Channel, FMath::Clamp(Volume, 0.0f, 1.0f));
	if (AmbientComponent) AmbientComponent->SetVolumeMultiplier(GetAmbientVolume());
}

float UFarmAudioSubsystem::GetChannelVolume(EFarmSoundChannel Channel) const
{
	const float* Volume = ChannelVolumes.Find(Channel);
	return Volume ? *Volume : 1.0f;
}

float UFarmAudioSubsystem::GetEffectiveVolume(EFarmSound Sound) const
{
	return GetChannelVolume(EFarmSoundChannel::Master) * GetChannelVolume(UFarmAudioSettings::GetChannel(Sound));
}

float UFarmAudioSubsystem::GetAmbientVolume() const
{
	return GetChannelVolume(EFarmSoundChannel::Master) * GetChannelVolume(EFarmSoundChannel::Ambient);
}
