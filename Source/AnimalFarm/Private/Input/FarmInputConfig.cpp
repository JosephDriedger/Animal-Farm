#include "Input/FarmInputConfig.h"

#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "InputTriggers.h"

namespace
{
	UInputModifierSwizzleAxis* Swizzle(UObject* Outer)
	{
		UInputModifierSwizzleAxis* Modifier = NewObject<UInputModifierSwizzleAxis>(Outer);
		Modifier->Order = EInputAxisSwizzle::YXZ;
		return Modifier;
	}

	UInputModifierNegate* Negate(UObject* Outer)
	{
		return NewObject<UInputModifierNegate>(Outer);
	}

	UInputModifierDeadZone* DeadZone(UObject* Outer)
	{
		UInputModifierDeadZone* Modifier = NewObject<UInputModifierDeadZone>(Outer);
		Modifier->LowerThreshold = 0.2f;
		return Modifier;
	}
}

UInputAction* UFarmInputConfig::MakeAction(const TCHAR* Name, bool bAxis2D, bool bAxis1D)
{
	UInputAction* Action = NewObject<UInputAction>(this, Name);
	Action->ValueType = bAxis2D ? EInputActionValueType::Axis2D
		: bAxis1D ? EInputActionValueType::Axis1D
		: EInputActionValueType::Boolean;
	return Action;
}

void UFarmInputConfig::MapButton(UInputAction* Action, std::initializer_list<FKey> Keys)
{
	for (const FKey& Key : Keys)
	{
		Context->MapKey(Action, Key);
	}
}

UFarmInputConfig* UFarmInputConfig::Create(UObject* Outer)
{
	UFarmInputConfig* Config = NewObject<UFarmInputConfig>(Outer ? Outer : GetTransientPackage());
	Config->Context = NewObject<UInputMappingContext>(Config, TEXT("IMC_Farm"));
	UInputMappingContext* Context = Config->Context;

	// Move: WASD, the arrow keys and the left stick, all camera-relative.
	Config->Move = Config->MakeAction(TEXT("IA_FarmMove"), true, false);
	auto MapMove = [Context, Move = Config->Move.Get()](const FKey& Key, bool bForwardAxis, bool bNegative)
	{
		FEnhancedActionKeyMapping& Mapping = Context->MapKey(Move, Key);
		if (bForwardAxis) Mapping.Modifiers.Add(Swizzle(Context));
		if (bNegative) Mapping.Modifiers.Add(Negate(Context));
	};
	MapMove(EKeys::W, true, false);
	MapMove(EKeys::Up, true, false);
	MapMove(EKeys::S, true, true);
	MapMove(EKeys::Down, true, true);
	MapMove(EKeys::D, false, false);
	MapMove(EKeys::Right, false, false);
	MapMove(EKeys::A, false, true);
	MapMove(EKeys::Left, false, true);
	{
		FEnhancedActionKeyMapping& Stick = Context->MapKey(Config->Move, EKeys::Gamepad_Left2D);
		Stick.Modifiers.Add(DeadZone(Context));
	}

	// Zoom: Ctrl and the mouse wheel, or the right stick up and down. The wheel on its own steps
	// through the hotbar (below).
	Config->Zoom = Config->MakeAction(TEXT("IA_FarmZoom"), false, true);
	Config->ZoomModifier = Config->MakeAction(TEXT("IA_FarmZoomModifier"), false, false);
	Config->MapButton(Config->ZoomModifier, { EKeys::LeftControl, EKeys::RightControl });
	{
		FEnhancedActionKeyMapping& Wheel = Context->MapKey(Config->Zoom, EKeys::MouseWheelAxis);
		UInputTriggerChordAction* WithCtrl = NewObject<UInputTriggerChordAction>(Context);
		WithCtrl->ChordAction = Config->ZoomModifier;
		Wheel.Triggers.Add(WithCtrl);
		// Fire only on the frames the wheel turns, not every frame Ctrl is held.
		UInputTriggerDown* Turning = NewObject<UInputTriggerDown>(Context);
		Turning->ActuationThreshold = UE_SMALL_NUMBER;
		Wheel.Triggers.Add(Turning);
	}
	{
		FEnhancedActionKeyMapping& Stick = Context->MapKey(Config->Zoom, EKeys::Gamepad_RightY);
		Stick.Modifiers.Add(DeadZone(Context));
	}

	Config->Interact = Config->MakeAction(TEXT("IA_FarmInteract"), false, false);
	Config->MapButton(Config->Interact, { EKeys::E, EKeys::Gamepad_FaceButton_Bottom });

	Config->UseTool = Config->MakeAction(TEXT("IA_FarmUseTool"), false, false);
	Config->MapButton(Config->UseTool, { EKeys::LeftMouseButton, EKeys::SpaceBar, EKeys::Gamepad_FaceButton_Left,
		EKeys::Gamepad_RightTrigger });

	// Mark the two corners of a new field plot on the tile in front.
	Config->PlotStart = Config->MakeAction(TEXT("IA_FarmPlotStart"), false, false);
	Config->MapButton(Config->PlotStart, { EKeys::H, EKeys::Gamepad_DPad_Left });
	Config->PlotEnd = Config->MakeAction(TEXT("IA_FarmPlotEnd"), false, false);
	Config->MapButton(Config->PlotEnd, { EKeys::J, EKeys::Gamepad_DPad_Right });

	Config->Inventory = Config->MakeAction(TEXT("IA_FarmInventory"), false, false);
	Config->MapButton(Config->Inventory, { EKeys::I, EKeys::Tab, EKeys::Gamepad_FaceButton_Top });

	Config->DropItem = Config->MakeAction(TEXT("IA_FarmDropItem"), false, false);
	Config->MapButton(Config->DropItem, { EKeys::G, EKeys::Gamepad_DPad_Down });

	Config->BuildMode = Config->MakeAction(TEXT("IA_FarmBuildMode"), false, false);
	Config->MapButton(Config->BuildMode, { EKeys::B, EKeys::Gamepad_DPad_Up });

	// Esc and P: the editor swallows Esc to stop Play In Editor, so P is there for testing.
	Config->Pause = Config->MakeAction(TEXT("IA_FarmPause"), false, false);
	Config->MapButton(Config->Pause, { EKeys::Escape, EKeys::P, EKeys::Gamepad_Special_Right });

	// Hotbar: step through the filled slots with the wheel or the shoulders, or pick one with the
	// number keys. The wheel is an axis rather than two buttons so a quick spin steps once per
	// notch. Zoom's Ctrl chord on the same axis makes Enhanced Input block this mapping while
	// Ctrl is held, so Ctrl and the wheel only zoom.
	Config->HotbarNext = Config->MakeAction(TEXT("IA_FarmHotbarNext"), false, false);
	Config->MapButton(Config->HotbarNext, { EKeys::Gamepad_RightShoulder });
	Config->HotbarPrevious = Config->MakeAction(TEXT("IA_FarmHotbarPrevious"), false, false);
	Config->MapButton(Config->HotbarPrevious, { EKeys::Gamepad_LeftShoulder });
	Config->HotbarScroll = Config->MakeAction(TEXT("IA_FarmHotbarScroll"), false, true);
	Context->MapKey(Config->HotbarScroll, EKeys::MouseWheelAxis);
	const FKey NumberKeys[] = { EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four, EKeys::Five, EKeys::Six,
		EKeys::Seven, EKeys::Eight };
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(NumberKeys); ++Index)
	{
		UInputAction* Action = Config->MakeAction(*FString::Printf(TEXT("IA_FarmHotbar%d"), Index + 1), false, false);
		Config->MapButton(Action, { NumberKeys[Index] });
		Config->HotbarSlots.Add(Action);
	}

	return Config;
}

TArray<FKey> UFarmInputConfig::KeysFor(const UInputAction* Action) const
{
	TArray<FKey> Keys;
	if (!Context) return Keys;
	for (const FEnhancedActionKeyMapping& Mapping : Context->GetMappings())
	{
		if (Mapping.Action == Action) Keys.Add(Mapping.Key);
	}
	return Keys;
}

TArray<UInputAction*> UFarmInputConfig::ButtonActions() const
{
	return { Interact, UseTool, PlotStart, PlotEnd, Inventory, DropItem, BuildMode, Pause, HotbarNext, HotbarPrevious };
}
