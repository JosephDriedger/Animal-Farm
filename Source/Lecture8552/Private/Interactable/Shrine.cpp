// Fill out your copyright notice in the Description page of Project Settings.


#include "Interactable/Shrine.h"

#include "Components/InventoryComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"


// Sets default values
AShrine::AShrine()
{
	BaseMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BaseMesh"));
	RootComponent = BaseMesh;
	
	ShrineLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("ShrineLight"));
	ShrineLight->SetupAttachment(RootComponent);
	ShrineLight->SetVisibility(false);
	bIsActive = false;
}

void AShrine::Activate()
{
	bIsActive = !bIsActive;
	ShrineLight->SetVisibility(bIsActive);
	
	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(-1, 3.0f, FColor::Green, TEXT("Shrine Activated"));
	}
}

void AShrine::Interact(AActor* Interactor, UPrimitiveComponent* HitComponent)
{
	if (bIsActive || !Interactor)
	{
		return;
	}
	UInventoryComponent* PlayerInv = Interactor->FindComponentByClass<UInventoryComponent>();
	if (!PlayerInv) return;
	
	if (RequiredRelic && PlayerInv->GetItems().Contains(RequiredRelic))
	{
		PlayerInv->RemoveItem(RequiredRelic);
		Activate();
	}
	else
	{
		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(-1, 2.0f, FColor::Red, TEXT("Missing Relic"));
		}
	}
}


