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
// Move is a 2D axis: X is right, Y is forward, both relative to the camera. Zoom and
// HotbarScroll are 1D axes, both on the mouse wheel: positive is the wheel turned up. The
// wheel alone steps through the hotbar; with Ctrl held it zooms instead. The rest are buttons
// that fire once per press.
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
	// Ctrl: held, it turns the mouse wheel from switching items to zooming.
	UPROPERTY(Transient) TObjectPtr<UInputAction> ZoomModifier;
	UPROPERTY(Transient) TObjectPtr<UInputAction> Interact;
	UPROPERTY(Transient) TObjectPtr<UInputAction> UseTool;
	UPROPERTY(Transient) TObjectPtr<UInputAction> PlotStart;
	UPROPERTY(Transient) TObjectPtr<UInputAction> PlotEnd;
	UPROPERTY(Transient) TObjectPtr<UInputAction> Inventory;
	UPROPERTY(Transient) TObjectPtr<UInputAction> DropItem;
	UPROPERTY(Transient) TObjectPtr<UInputAction> BuildMode;
	UPROPERTY(Transient) TObjectPtr<UInputAction> Pause;
	// The shoulder buttons. With a mouse, HotbarScroll does the same job.
	UPROPERTY(Transient) TObjectPtr<UInputAction> HotbarNext;
	UPROPERTY(Transient) TObjectPtr<UInputAction> HotbarPrevious;
	// The mouse wheel: down steps to the next filled slot, up to the previous one.
	UPROPERTY(Transient) TObjectPtr<UInputAction> HotbarScroll;
	// Keys 1 to 8, one action per hotbar slot. Keyboard only: a gamepad steps with the shoulders.
	UPROPERTY(Transient) TArray<TObjectPtr<UInputAction>> HotbarSlots;


	// Above the editor-made contexts the controller adds at 0, so where both map a key
	// (WASD, E, the mouse buttons) these bindings win.
	static constexpr int32 Priority = 1;

	// The keys mapped to Action in this config's context.
	TArray<FKey> KeysFor(const UInputAction* Action) const;

	// The button actions, for checks that every one has both kinds of binding (the hotbar's
	// step buttons get theirs on a mouse from HotbarScroll) and that no two share a key.
	TArray<UInputAction*> ButtonActions() const;

private:
	UInputAction* MakeAction(const TCHAR* Name, bool bAxis2D, bool bAxis1D);
	void MapButton(UInputAction* Action, std::initializer_list<FKey> Keys);
};
