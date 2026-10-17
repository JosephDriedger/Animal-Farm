// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Interactable.h"
#include "GameFramework/Actor.h"
#include "Shrine.generated.h"

class UItemDataAsset;
class UPointLightComponent;

UCLASS()
class LECTURE8552_API AShrine : public AActor, public IInteractable
{
	GENERATED_BODY()

public:
	// Sets default values for this actor's properties
	AShrine();
	
	void Activate();
	virtual void Interact(AActor* Interactor, UPrimitiveComponent* HitComponent) override;
	
	bool bIsActive = false;
	
protected:
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> BaseMesh;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UPointLightComponent> ShrineLight;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shrine Requirements")
	TObjectPtr<UItemDataAsset> RequiredRelic;
};
