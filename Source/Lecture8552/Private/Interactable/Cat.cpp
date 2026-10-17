// Fill out your copyright notice in the Description page of Project Settings.


#include "Interactable/Cat.h"

#include "Animation/Skeleton.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"


// Sets default values
ACat::ACat()
{
	
	BaseMesh =  CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("BaseMesh"));
	RootComponent = BaseMesh;
	
	bIsActive = false;
	
	LeftLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("LeftLight"));
	LeftLight->SetupAttachment(RootComponent);
	LeftLight->SetVisibility(bIsActive);
	
	RightLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("RightLight"));
	RightLight->SetupAttachment(RootComponent);
	RightLight->SetVisibility(bIsActive);
	
}

void ACat::Animate()
{
	bIsActive = !bIsActive;
	LeftLight->SetVisibility(bIsActive);
	RightLight->SetVisibility(bIsActive);
	
}

void ACat::Interact(AActor* Interactor, UPrimitiveComponent* HitComponent)
{
	Animate();
}



