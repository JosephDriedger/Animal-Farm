#pragma once

#include "CoreMinimal.h"
#include "InputCoreTypes.h"
#include "UObject/Object.h"
#include "FarmInputConfig.generated.h"

class UInputAction;
class UInputMappingContext;

// Every player action and its keyboard and gamepad keys (#10), built in code rather than as
// editor assets so the bindings can be read, reviewed and tested as text.
//
// Move is a 2D axis: X is right, Y is forward, both relative to the camera. Zoom is a 1D
// axis: positive zooms in. The rest are buttons that fire once per press.
UCLASS()
class ANIMALFARM_API UFarmInputConfig : public UObject
{
	GENERATED_BODY()

public:
	// Builds the actions and the mapping context.
	static UFarmInputConfig* Create(UObject* Outer);

	UPROPERTY(Transient) TObjectPtr<UInputMappingContext> Context;

	UPROPERTY(Transient) TObjectPtr<UInputAction> Move;
	UPROPERTY(Transient) TObjectPtr<UInputAction> Zoom;
	UPROPERTY(Transient) TObjectPtr<UInputAction> Interact;
	UPROPERTY(Transient) TObjectPtr<UInputAction> UseTool;
	UPROPERTY(Transient) TObjectPtr<UInputAction> PlotStart;
	UPROPERTY(Transient) TObjectPtr<UInputAction> PlotEnd;
	UPROPERTY(Transient) TObjectPtr<UInputAction> Inventory;
	UPROPERTY(Transient) TObjectPtr<UInputAction> DropItem;
	UPROPERTY(Transient) TObjectPtr<UInputAction> BuildMode;
	UPROPERTY(Transient) TObjectPtr<UInputAction> Pause;
	UPROPERTY(Transient) TObjectPtr<UInputAction> HotbarNext;
	UPROPERTY(Transient) TObjectPtr<UInputAction> HotbarPrevious;
	// Keys 1 to 8, one action per hotbar slot. Keyboard only: a gamepad steps with the shoulders.
	UPROPERTY(Transient) TArray<TObjectPtr<UInputAction>> HotbarSlots;


	// Above the editor-made contexts the controller adds at 0, so where both map a key
	// (WASD, E, the mouse buttons) these bindings win.
	static constexpr int32 Priority = 1;

	// The keys mapped to Action in this config's context.
	TArray<FKey> KeysFor(const UInputAction* Action) const;

	// The button actions, for checks that every one has both kinds of binding.
	TArray<UInputAction*> ButtonActions() const;

private:
	UInputAction* MakeAction(const TCHAR* Name, bool bAxis2D, bool bAxis1D);
	void MapButton(UInputAction* Action, std::initializer_list<FKey> Keys);
};
