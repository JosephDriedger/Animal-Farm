#pragma once

#include "CoreMinimal.h"
#include "FarmMenuTypes.generated.h"

// Which menu a sub-screen was opened from, so closing settings or the slot list goes back
// there instead of dropping the player straight into the farm.
UENUM()
enum class EFarmMenu : uint8
{
	// Opened from the game itself (F10 settings), so closing returns to play.
	None,
	MainMenu,
	PauseMenu
};
