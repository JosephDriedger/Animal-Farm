#include "Buildings/ProcessingBuilding.h"

#include "Components/FarmMilestonesComponent.h"
#include "Character/PlayerCharacter.h"
#include "Components/StorageComponent.h"
#include "Data/ItemCatalog.h"
#include "Data/ItemDataAsset.h"
#include "Environment/FarmDayCycleSubsystem.h"
#include "UObject/ConstructorHelpers.h"

AProcessingBuilding::AProcessingBuilding()
{
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Storage = CreateDefaultSubobject<UStorageComponent>(TEXT("Storage"));
	Storage->SetDefaultCapacity(8);

	static ConstructorHelpers::FObjectFinder<UItemCatalog> DefaultCatalog(TEXT("/Game/_Main/Data/Items/DA_ItemCatalog.DA_ItemCatalog"));
	if (DefaultCatalog.Succeeded()) ItemCatalog = DefaultCatalog.Object;
}

void AProcessingBuilding::BeginPlay()
{
	Super::BeginPlay();
	if (UFarmDayCycleSubsystem* Cycle = UFarmDayCycleSubsystem::Get(this)) Cycle->OnNewDay.AddDynamic(this, &AProcessingBuilding::HandleNewDay);
}

void AProcessingBuilding::EndPlay(const EEndPlayReason::Type Reason)
{
	if (UFarmDayCycleSubsystem* Cycle = UFarmDayCycleSubsystem::Get(this)) Cycle->OnNewDay.RemoveDynamic(this, &AProcessingBuilding::HandleNewDay);
	Super::EndPlay(Reason);
}

void AProcessingBuilding::Interact(AActor* Interactor, UPrimitiveComponent* HitComponent)
{
	if (APlayerCharacter* Player = Cast<APlayerCharacter>(Interactor)) Player->OpenStorage(Storage);
}

UItemDataAsset* AProcessingBuilding::FindItem(FName ItemID) const
{
	return ItemCatalog ? ItemCatalog->FindItem(ItemID) : nullptr;
}

bool AProcessingBuilding::HasWork() const
{
	if (!Storage) return false;
	for (const FProcessingRecipe& Recipe : Recipes)
	{
		UItemDataAsset* Input = FindItem(Recipe.InputID);
		if (Input && FindItem(Recipe.OutputID) && Storage->GetQuantity(Input) >= FMath::Max(Recipe.InputCount, 1)) return true;
	}
	return false;
}

int32 AProcessingBuilding::Process()
{
	if (!Storage) return 0;
	int32 Made = 0;
	for (const FProcessingRecipe& Recipe : Recipes)
	{
		UItemDataAsset* Input = FindItem(Recipe.InputID);
		UItemDataAsset* Output = FindItem(Recipe.OutputID);
		const int32 InputCount = FMath::Max(Recipe.InputCount, 1);
		const int32 OutputCount = FMath::Max(Recipe.OutputCount, 1);
		if (!Input || !Output) continue;
		while (Made + OutputCount <= MaxOutputPerDay && Storage->GetQuantity(Input) >= InputCount)
		{
			// Take the input first, so the room it frees counts; put it back if the output won't fit.
			if (!Storage->RemoveItems(Input, InputCount)) break;
			if (Storage->GetAddableQuantity(Output) < OutputCount)
			{
				Storage->AddItems(Input, InputCount);
				break;
			}
			Storage->AddItems(Output, OutputCount);
			Made += OutputCount;
		}
	}
	UFarmMilestonesComponent::Report(this, EFarmStat::GoodsMade, Made);
	return Made;
}

void AProcessingBuilding::HandleNewDay(int32 Day)
{
	Process();
}
