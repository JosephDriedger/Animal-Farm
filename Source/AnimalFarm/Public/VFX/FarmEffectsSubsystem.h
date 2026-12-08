#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Tilemap/TileGrid.h"
#include "VFX/FarmEffectsSettings.h"
#include "FarmEffectsSubsystem.generated.h"

class UNiagaraComponent;
class UNiagaraSystem;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnFarmEffectPlayed, EFarmEffect, Effect, FVector, Location, UNiagaraComponent*, Component);

// Plays farm particle effects in a game world. Call PlayAtLocation from gameplay code or a
// Blueprint; which Niagara system plays is set in Project Settings > Game > Farm Effects.
// It also sparkles each crop as it ripens, by listening to the tile grids.
UCLASS()
class ANIMALFARM_API UFarmEffectsSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	// Spawns the effect's system at Location (on the ground; the settings raise it). Returns
	// the Niagara component, or null when the effect has no system or there is no game world.
	UFUNCTION(BlueprintCallable, Category = "Effects", meta = (WorldContext = "WorldContext"))
	static UNiagaraComponent* PlayAtLocation(const UObject* WorldContext, EFarmEffect Effect, FVector Location);

	// The system assigned to an effect in the effects settings, or null.
	UFUNCTION(BlueprintPure, Category = "Effects")
	static UNiagaraSystem* GetEffectSystem(EFarmEffect Effect);

	// Broadcast after every effect plays, so a Blueprint can add to it (a sound, a camera shake)
	// or tune the spawned component.
	UPROPERTY(BlueprintAssignable, Category = "Effects")
	FOnFarmEffectPlayed OnEffectPlayed;

	// How many effects have played in this world (for tests).
	int32 GetPlayCount(EFarmEffect Effect) const { return PlayCounts.FindRef(Effect); }

	static UFarmEffectsSubsystem* Get(const UObject* WorldContext);

	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;

private:
	// Loaded at begin play so the first effect doesn't hitch.
	UPROPERTY(Transient)
	TMap<EFarmEffect, TObjectPtr<UNiagaraSystem>> LoadedSystems;

	TMap<EFarmEffect, int32> PlayCounts;

	// The grids whose crops it watches.
	TArray<TWeakObjectPtr<ATileGrid>> Grids;

	UFUNCTION()
	void HandleCropStageChanged(FIntPoint GridPosition, EPlantType Plant, int32 Stage);

	UNiagaraComponent* Play(EFarmEffect Effect, const FVector& Location);
};
