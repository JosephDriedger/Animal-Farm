#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "FarmAudioSettings.generated.h"

class USoundBase;

// Every one-shot sound the game plays. Gameplay code asks for a sound by this name and
// the audio settings decide which asset (if any) plays.
UENUM(BlueprintType)
enum class EFarmSound : uint8
{
	ClearTile,
	PlacePlot,
	Plant,
	Water,
	Harvest,
	Feed,
	PickUp,
	Drop,
	Buy,
	Sell,
	Coin,
	PromptComplete,
	UIClick,
	UIOpen,
	UIClose,
	UIError
};

// Mixer channels. The settings menu sets one volume per channel.
UENUM(BlueprintType)
enum class EFarmSoundChannel : uint8
{
	Master,
	Effects,
	Interface,
	Ambient
};

// Which asset plays for each farm sound, plus the ambient farm loop.
// Edit in Project Settings > Game > Farm Audio. Saved to Config/DefaultGame.ini.
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Farm Audio"))
class ANIMALFARM_API UFarmAudioSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UFarmAudioSettings();

	virtual FName GetCategoryName() const override { return TEXT("Game"); }

	// Sound asset for each action. Unassigned sounds are skipped silently.
	UPROPERTY(Config, EditAnywhere, Category = "Effects")
	TMap<EFarmSound, TSoftObjectPtr<USoundBase>> Sounds;

	// Looping background audio for the farm (birds, wind, animals). Should be set to loop.
	UPROPERTY(Config, EditAnywhere, Category = "Ambient")
	TSoftObjectPtr<USoundBase> AmbientLoop;

	UPROPERTY(Config, EditAnywhere, Category = "Ambient", meta = (ClampMin = "0.0", Units = "s"))
	float AmbientFadeInSeconds = 2.0f;

	// Interface sounds use the Interface channel; everything else uses Effects.
	static EFarmSoundChannel GetChannel(EFarmSound Sound);

	static const UFarmAudioSettings* Get() { return GetDefault<UFarmAudioSettings>(); }
};
