#include "VFX/FarmEffectsSettings.h"

#include "NiagaraSystem.h"

UFarmEffectsSettings::UFarmEffectsSettings()
{
	SectionName = TEXT("FarmEffects");

	auto Add = [this](EFarmEffect Effect, const TCHAR* Path, float Scale, float Height)
	{
		FFarmEffectSettings Entry;
		Entry.System = TSoftObjectPtr<UNiagaraSystem>(FSoftObjectPath(Path));
		Entry.Scale = Scale;
		Entry.HeightOffset = Height;
		Effects.Add(Effect, Entry);
	};
	const TCHAR* Directional = TEXT("/Niagara/DefaultAssets/Templates/Systems/DirectionalBurst.DirectionalBurst");
	const TCHAR* Radial = TEXT("/Niagara/DefaultAssets/Templates/Systems/RadialBurst.RadialBurst");
	Add(EFarmEffect::ClearTile, Directional, 0.5f, 10.0f);
	Add(EFarmEffect::Plant, Directional, 0.25f, 5.0f);
	Add(EFarmEffect::Water, Directional, 0.3f, 5.0f);
	Add(EFarmEffect::Harvest, Radial, 0.35f, 40.0f);
	Add(EFarmEffect::Feed, Radial, 0.25f, 30.0f);
	Add(EFarmEffect::CropRipe, Radial, 0.2f, 40.0f);
}
