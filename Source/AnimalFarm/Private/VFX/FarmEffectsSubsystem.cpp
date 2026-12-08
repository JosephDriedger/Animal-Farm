#include "VFX/FarmEffectsSubsystem.h"

#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"

UFarmEffectsSubsystem* UFarmEffectsSubsystem::Get(const UObject* WorldContext)
{
	if (!WorldContext || !GEngine) return nullptr;
	const UWorld* World = GEngine->GetWorldFromContextObject(WorldContext, EGetWorldErrorMode::ReturnNull);
	return World ? World->GetSubsystem<UFarmEffectsSubsystem>() : nullptr;
}

bool UFarmEffectsSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	// Game and PIE worlds only; editor preview worlds stay still.
	const UWorld* World = Cast<UWorld>(Outer);
	return World && World->IsGameWorld() && Super::ShouldCreateSubsystem(Outer);
}

void UFarmEffectsSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	for (const TPair<EFarmEffect, FFarmEffectSettings>& Pair : UFarmEffectsSettings::Get()->Effects)
	{
		if (UNiagaraSystem* System = Pair.Value.System.LoadSynchronous()) LoadedSystems.Add(Pair.Key, System);
	}
	for (TActorIterator<ATileGrid> It(&InWorld); It; ++It)
	{
		It->OnCropStageChanged.AddUniqueDynamic(this, &UFarmEffectsSubsystem::HandleCropStageChanged);
		Grids.Add(*It);
	}
}

UNiagaraSystem* UFarmEffectsSubsystem::GetEffectSystem(EFarmEffect Effect)
{
	const FFarmEffectSettings* Entry = UFarmEffectsSettings::Get()->Effects.Find(Effect);
	return Entry ? Entry->System.LoadSynchronous() : nullptr;
}

UNiagaraComponent* UFarmEffectsSubsystem::PlayAtLocation(const UObject* WorldContext, EFarmEffect Effect, FVector Location)
{
	UFarmEffectsSubsystem* Subsystem = Get(WorldContext);
	return Subsystem ? Subsystem->Play(Effect, Location) : nullptr;
}

UNiagaraComponent* UFarmEffectsSubsystem::Play(EFarmEffect Effect, const FVector& Location)
{
	const FFarmEffectSettings* Entry = UFarmEffectsSettings::Get()->Effects.Find(Effect);
	if (!Entry) return nullptr;
	UNiagaraSystem* System = LoadedSystems.FindRef(Effect);
	if (!System) System = Entry->System.LoadSynchronous();
	if (!System) return nullptr;

	const FVector At = Location + FVector(0.0f, 0.0f, Entry->HeightOffset);
	UNiagaraComponent* Component = UNiagaraFunctionLibrary::SpawnSystemAtLocation(GetWorld(), System, At,
		FRotator::ZeroRotator, FVector(Entry->Scale), /*bAutoDestroy*/ true, /*bAutoActivate*/ true, ENCPoolMethod::AutoRelease);
	PlayCounts.FindOrAdd(Effect)++;
	OnEffectPlayed.Broadcast(Effect, At, Component);
	return Component;
}

void UFarmEffectsSubsystem::HandleCropStageChanged(FIntPoint GridPosition, EPlantType Plant, int32 Stage)
{
	for (const TWeakObjectPtr<ATileGrid>& Grid : Grids)
	{
		if (Grid.IsValid() && Grid->IsCropRipe(GridPosition))
		{
			Play(EFarmEffect::CropRipe, Grid->GridToWorldPosition(GridPosition));
			return;
		}
	}
}
