#include "Buildings/FarmDecoration.h"

#include "Components/SceneComponent.h"

AFarmDecoration::AFarmDecoration()
{
	PrimaryActorTick.bCanEverTick = false;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}
