#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "FarmEffectsSettings.generated.h"

class UNiagaraSystem;

// Every particle effect the game plays. Gameplay code asks for an effect by this name and the
// effects settings decide which Niagara system (if any) plays, like EFarmSound does for audio.
UENUM(BlueprintType)
enum class EFarmEffect : uint8
{
	// Dust and leaves as the hoe clears an overgrown tile.
	ClearTile,
	Plant,
	Water,
	// The player or a farmhand harvesting a crop or an animal's product.
	Harvest,
	Feed,
	// A crop finishing its last growth stage.
	CropRipe
};

// One effect's Niagara system and how it is placed.
USTRUCT(BlueprintType)
struct ANIMALFARM_API FFarmEffectSettings
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Effect")
	TSoftObjectPtr<UNiagaraSystem> System;

	// The engine's template systems are sized for a large scene; the farm's tiles are 1 m.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Effect", meta = (ClampMin = "0.01"))
	float Scale = 1.0f;

	// Raises the effect off the ground (cm).
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Effect", meta = (Units = "cm"))
	float HeightOffset = 0.0f;
};

// Which Niagara system plays for each farm effect.
// Edit in Project Settings > Game > Farm Effects. Saved to Config/DefaultGame.ini.
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Farm Effects"))
class ANIMALFARM_API UFarmEffectsSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	// Starts every effect on one of the Niagara plugin's template bursts (engine content,
	// UE EULA), so the game has effects with no assets of its own.
	UFarmEffectsSettings();

	virtual FName GetCategoryName() const override { return TEXT("Game"); }

	// Unassigned effects are skipped silently.
	UPROPERTY(Config, EditAnywhere, Category = "Effects")
	TMap<EFarmEffect, FFarmEffectSettings> Effects;

	static const UFarmEffectsSettings* Get() { return GetDefault<UFarmEffectsSettings>(); }
};
