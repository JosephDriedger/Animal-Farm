# Main game screen (HUD) (#59)

![The main game screen, with where each panel opens](images/hud-sketch.png)

`images/hud-sketch.svg` is the source; `images/hud-sketch.png` (1920 × 1080) is the copy for the design document. The positions and sizes come from the code, at a 1920 × 1080 reference size. The farm behind the HUD is only a sketch.

| Element | Where | When | Code |
| --- | --- | --- | --- |
| Day, time, season and weather | Top left, 32 px in and 24 px down | Always | `UMainHUD::CreateDayClock` |
| "Day N" banner | Centre, a third of the way down | For a moment on each new day, with the season or weather, what the shipping cart sold and where the farm was saved | `UMainHUD::ShowBanner` |
| Money | Top right, 32 px in and 24 px down | Always | `UMainHUD::CreateDefaultMoneyText` |
| First-day tips | Top centre, 640 px wide | During the first day until skipped (F1) or finished | `UFirstDayGuideComponent`, `UGuidePromptWidget` |
| Hotbar | Bottom centre, 20 px up: 8 slots and key hints | Always | `UMainHUD::CreateHotbar` |
| Milestone and rank banners | Where the day banner goes | When a milestone or a new rank is reached, one after another and never over the day banner | `UMainHUD::HandleMilestoneReached`, `HandleRankReached` |
| Need indicators | Over each animal | While it's hungry or has a product ready | `UNeedIndicatorComponent` (see `need-indicators.md`) |
| Interact target | Outlined in front of the player | While something can be used | `APlayerCharacter::SetHighlight` |
| Inventory, shop, storage | Centred: 720 × 600, 720 × 640, 1180 × 640 | While open; the game behind is dimmed and the player stops | `APlayerCharacter::ShowPanel` |
| Build mode | Docked on the right, 360 × 560 | While open; the player can still walk | `APlayerCharacter::ToggleBuildMode` (see `build-mode.md`) |

To update the sketch after a layout change, edit the SVG, then render the PNG again, for example with Edge:

```powershell
& "${env:ProgramFiles(x86)}\Microsoft\Edge\Application\msedge.exe" --headless=new --disable-gpu --hide-scrollbars --window-size=1920,1080 --screenshot="$PWD\docs\images\hud-sketch.png" "file:///$($PWD -replace '\\','/')/docs/images/hud-sketch.svg"
```
