#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interactable/Interactable.h"
#include "OrderBoard.generated.h"

class UFarmOrdersComponent;
class UStaticMeshComponent;

// The order board by the shop: press E at it to see what the townsfolk want and hand it over.
// The orders themselves live on the player (UFarmOrdersComponent); the board shows a paper
// note for each one that's open.
UCLASS()
class ANIMALFARM_API AOrderBoard : public AActor, public IInteractable
{
	GENERATED_BODY()

public:
	AOrderBoard();

	virtual void Interact(AActor* Interactor, UPrimitiveComponent* HitComponent) override;

	// How many notes are pinned up now.
	UFUNCTION(BlueprintPure, Category = "Orders")
	int32 GetShownNotes() const;

	// Pins up one note per open order, up to the number of notes.
	UFUNCTION(BlueprintCallable, Category = "Orders")
	void ShowNotes(int32 Count);

protected:
	virtual void BeginPlay() override;

	// Two posts, the board between them and a plank along the top.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TArray<TObjectPtr<UStaticMeshComponent>> Frame;

	// The fence panel the notes are pinned to. It blocks the player and takes the interact trace.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Board;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TArray<TObjectPtr<UStaticMeshComponent>> Notes;

	UPROPERTY(EditAnywhere, Category = "Orders")
	FLinearColor NoteColor = FLinearColor(0.93f, 0.88f, 0.74f);

private:
	UPROPERTY()
	TObjectPtr<UMaterialInterface> NoteMaterial;

	UPROPERTY()
	TObjectPtr<UFarmOrdersComponent> WatchedOrders;

	FTimerHandle WatchTimer;

	// Finds the player's orders once they're about, then keeps the notes in step with them.
	void WatchPlayerOrders();

	UFUNCTION()
	void RefreshNotes();
};
