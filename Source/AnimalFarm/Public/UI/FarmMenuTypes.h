#pragma once

#include "CoreMinimal.h"
#include "FarmMenuTypes.generated.h"

// Every screen the menu system can show. The system keeps a stack of these, so Back always
// returns to the screen the player came from, however deep they went.
UENUM()
enum class EFarmMenu : uint8
{
	// Nothing open: the player is out in the farm.
	None,
	// Title screen.
	MainMenu,
	// Esc during play.
	PauseMenu,
	// Audio, graphics and the controls reference.
	Settings,
	// The slot list, opened to write a save.
	SaveSlots,
	// The same list, opened to read one.
	LoadSlots,
	// Yes/no prompt in front of whatever asked for it.
	Confirm
};
