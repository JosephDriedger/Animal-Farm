#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Audio/FarmAudioSettings.h"
#include "FarmAudioSubsystem.generated.h"

class UAudioComponent;
class USoundBase;

// Plays farm sound effects and the ambient loop for a game world, and applies the
// per-channel volumes from the settings menu. Call Play / PlayAtLocation from gameplay
// code; which asset plays is set in Project Settings > Game > Farm Audio.
UCLASS()
class ANIMALFARM_API UFarmAudioSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	// Plays a 2D sound (UI, or something the local player just did).
	UFUNCTION(BlueprintCallable, Category = "Audio", meta = (WorldContext = "WorldContext"))
	static void Play(const UObject* WorldContext, EFarmSound Sound);

	// Plays a positioned sound in the world (a tile being watered, a crate dropped).
	UFUNCTION(BlueprintCallable, Category = "Audio", meta = (WorldContext = "WorldContext"))
	static void PlayAtLocation(const UObject* WorldContext, EFarmSound Sound, FVector Location);

	UFUNCTION(BlueprintCallable, Category = "Audio")
	void StartAmbient();

	UFUNCTION(BlueprintCallable, Category = "Audio")
	void StopAmbient(float FadeOutSeconds = 1.0f);

	UFUNCTION(BlueprintPure, Category = "Audio")
	bool IsAmbientPlaying() const;

	// 0..1. Master scales every other channel.
	UFUNCTION(BlueprintCallable, Category = "Audio")
	void SetChannelVolume(EFarmSoundChannel Channel, float Volume);

	UFUNCTION(BlueprintPure, Category = "Audio")
	float GetChannelVolume(EFarmSoundChannel Channel) const;

	// Final multiplier for a sound: its channel volume times master.
	UFUNCTION(BlueprintPure, Category = "Audio")
	float GetEffectiveVolume(EFarmSound Sound) const;

	// The asset assigned to a sound in the audio settings, or null.
	UFUNCTION(BlueprintPure, Category = "Audio")
	static USoundBase* GetSoundAsset(EFarmSound Sound);

	static UFarmAudioSubsystem* Get(const UObject* WorldContext);

	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

private:
	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> AmbientComponent;

	TMap<EFarmSoundChannel, float> ChannelVolumes;

	float GetAmbientVolume() const;
};
