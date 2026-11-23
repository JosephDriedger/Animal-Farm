#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameUserSettings.h"
#include "Audio/FarmAudioSettings.h"
#include "FarmGameUserSettings.generated.h"

// Player settings saved to GameUserSettings.ini: the engine's graphics settings plus the
// farm's audio channel volumes. Registered in DefaultEngine.ini (GameUserSettingsClassName).
UCLASS(Config = GameUserSettings, ConfigDoNotCheckDefaults)
class ANIMALFARM_API UFarmGameUserSettings : public UGameUserSettings
{
	GENERATED_BODY()

public:
	UFarmGameUserSettings();

	// The engine's settings object, or null if the project isn't configured to use this class.
	UFUNCTION(BlueprintPure, Category = "Settings")
	static UFarmGameUserSettings* GetFarmSettings();

	UFUNCTION(BlueprintPure, Category = "Settings|Audio")
	float GetVolume(EFarmSoundChannel Channel) const;

	// 0..1. Call ApplyAudio to hear the change and SaveSettings to keep it.
	UFUNCTION(BlueprintCallable, Category = "Settings|Audio")
	void SetVolume(EFarmSoundChannel Channel, float Volume);

	// Pushes the saved volumes to the world's audio subsystem.
	UFUNCTION(BlueprintCallable, Category = "Settings|Audio", meta = (WorldContext = "WorldContext"))
	void ApplyAudio(const UObject* WorldContext) const;

	virtual void SetToDefaults() override;

private:
	UPROPERTY(Config)
	float MasterVolume = 1.0f;

	UPROPERTY(Config)
	float EffectsVolume = 1.0f;

	UPROPERTY(Config)
	float InterfaceVolume = 1.0f;

	UPROPERTY(Config)
	float AmbientVolume = 0.8f;

	float* FindVolume(EFarmSoundChannel Channel);
};
