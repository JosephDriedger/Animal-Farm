# UI style

Every panel (inventory, storage, shop, build mode, menus, settings, save slots, first-day prompts) is built in C++ from the helpers in `Source/AnimalFarm/Public/UI/FarmUIStyle.h`. Change the look there and every screen follows.

## The look

The look is cozy and hand-made, to match the cubic low-poly farm and the cream-and-brown item icons:

| Piece | Look | Helper |
| --- | --- | --- |
| Windows | Parchment in a wooden frame | `MakePanel` |
| Titles | A red ribbon across the top of the window | `AddTitleRibbon(Tree, Panel, Title)` |
| Main action (buy, confirm, the selected tab) | Wood button with cream text | `EButtonKind::Primary`, `TabActive` |
| Everything else | Parchment button with a brown edge | `Secondary`, `Option`, `Tab`, `Slot` |
| Held inventory slot | Parchment washed leaf-green | `SlotActive` |
| Steppers and close buttons | Round parchment button | `Icon` |
| Scrollbars | Wooden thumb | `StyleScrollBox` |
| Meters | The green bar | `StyleMeter` |
| Text | Fredoka: SemiBold for titles, buttons and amounts; Regular for the rest | `Font`, `MakeText`, `SetFont` |

`SetButtonLabel` picks the label colour from the button kind: cream on wood, brown on parchment. `StyleButton` recolours an existing label when a button changes kind (a tab being selected).

Colours are in `FarmUI::Colors`:
- The wood, parchment and outline colours are sampled from the art, so code-drawn cards, wells and key caps blend in.
- Use `Text` and `Muted` for text on parchment, and `OnDark` on wood.
- `Gold` is a dark amber for money and prices; bright gold doesn't read on parchment.
- `Good` and `Danger` are for status lines.

## Art and fonts

| | Source | Licence | In the project |
| --- | --- | --- | --- |
| Panels, buttons, ribbon, scrollbar, bar | Kenney "UI Pack - Adventure" | CC0 | `Art/ThirdParty/Kenney/UIPackAdventure` → `/Game/_Main/UI/Kit/T_UI_*` |
| Font | Fredoka (Google Fonts) | SIL OFL 1.1 | `Art/ThirdParty/Fonts/Fredoka` → `/Game/_Main/UI/Fonts/Fredoka_Regular`, `Fredoka_SemiBold` |

Only the pieces in use are kept: the pack's 2× PNGs, drawn at about half size so edges stay sharp. They're imported as UI textures (no mips, never streamed). To use another piece:
1. Copy it from the pack into the `Art` folder.
2. Import it as `T_UI_<name>` with the same settings.
3. Load it with the `Sliced` helper in `FarmUIStyle.cpp`.

If the textures or fonts are missing, the helpers fall back to plain rounded boxes and the engine font, so nothing breaks.

## Checking the screens

`AnimalFarm.UI.Gallery` builds every panel with sample contents. Run with `-UIGallery`, and without `-nullrhi`, to render each one at 1920×1080. Every panel is placed and sized as in the game and drawn over the dim backdrop. The PNGs go to `Saved/Automation/UIGallery/`. Add `-UIGalleryBackground=<png>` to put a screenshot of the farm behind them.

```powershell
& "C:/UE_5.8.0/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" "D:\Animal-Farm\AnimalFarm.uproject" '-ExecCmds=Automation RunTests AnimalFarm.UI.Gallery; Quit' -unattended -nopause -nosplash -NoSound -RenderOffscreen -UIGallery
```

## Branding

- `Content/Splash/Splash.bmp` is the window Unreal shows while the game boots, and `EdSplash.bmp` the one it shows while the editor loads. Both are the farm painting with the logo on it, at 960×540.
- The title screen draws the splash painting (`/Game/_Main/UI/Branding/T_AnimalFarm_Splash`, which has the logo on its left) across the whole screen and moves the menus to the right. The first time it appears after boot it fades in from black. Without that texture it falls back to the plain dark shade.
- The source images are in `Art/Branding/`. Re-import them as UI textures (UserInterface2D compression, UI texture group, no mipmaps) when they change.
