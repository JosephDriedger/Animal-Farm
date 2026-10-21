// Fill out your copyright notice in the Description page of Project Settings.


#include "Interactable/Crate.h"

#include "Components/InventoryComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"


// Sets default values
ACrate::ACrate()
{
	BaseMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BaseMesh"));
	RootComponent = BaseMesh;
	
	Lid = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("Lid"));
	Lid->SetupAttachment(RootComponent);
}

void ACrate::Open()
{
	if (Lid)
	{
		Lid->Play(false);
	}
}

void ACrate::Interact(AActor* Interactor, UPrimitiveComponent* HitComponent)
{
	Open();
	
	if (LootCount == 0) return;
	
	if (UInventoryComponent* PlayerInv = Interactor->FindComponentByClass<UInventoryComponent>())
	{
		UE_LOG(LogTemp, Warning, TEXT("Add item from crate"));
		PlayerInv->AddItem(LootItem);
	}
}



