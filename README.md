# Animal Farm

An Unreal Engine 5 farm simulator. The [game design document](https://docs.google.com/document/d/1-y4kWTthXlSRrRjEApCw7S_EydUUxaAYT0Y1k2gzilo/edit) describes the MVP and team responsibilities.

## Shared asset ownership

Unreal `.uasset` and `.umap` files are binary. Git LFS stores them, but does not make their contents mergeable or automatically reserve them. Each shared asset or map has exactly **one editing owner at a time**, including changes made indirectly when saving a Blueprint, compiling dependent Blueprints, moving assets, or fixing redirectors.

These defaults follow the design document's roles. The most specific matching row wins; the fallback covers new assets until the team assigns a more specific owner.

| Asset or scope | Default editing owner |
| --- | --- |
| All maps (`Content/**/*.umap`, including `Content/Lvl_Main.umap`) and their external actors/objects (`__ExternalActors__`, `__ExternalObjects__`) | Quinn Thompson (`qthompson2`) |
| `Content/_Main/Data/`, `Content/_Main/UI/`, `Content/_Main/Audio/`, and future inventory, storage, shop, build-mode UI, menu, item icon, or sound assets | Joey Driedger (`JosephDriedger`) |
| `Content/_Main/Input/`, `Content/_Main/Character/`, and NPC/interaction assets (including `BP_PlayerCharacter` and `BP_AnimalFarmPlayerController`) | Jeffrey Chou (`Jeffrey-Chou`) |
| Environment, tile, building, growth, automation, and persistence assets | Quinn Thompson (`qthompson2`) |
| `Content/_Main/Blueprints/BP_AnimalFarmGameMode.uasset` and any other asset without a more specific assignment | Jeffrey Chou (`Jeffrey-Chou`) |

### Claiming and handing off an asset

1. Before editing, check the related GitHub issue for an active handoff and contact the current owner. A branch or pull request alone is not a claim. If there is no recorded handoff, the default owner above owns the asset.
2. Record the exact repository paths, outgoing owner, incoming owner, and related branch/PR in that issue. Both people must acknowledge the handoff **before** the incoming owner edits. Record only one incoming owner per asset. For a new asset outside your scope, agree on its owner before creating it.
3. The outgoing owner saves, commits, and pushes all changes for those paths, then stops editing them. The incoming owner starts from that commit (or waits for its PR to merge and updates from `main`). Include dependencies and redirectors in the handoff when needed. Map ownership includes its external actor/object packages; coordinate map changes as one unit.
4. Keep the assignment until the work is merged or explicitly handed back. Record completion and return to the default owner in the same issue; the default owner waits for that handback before resuming edits. Extend or transfer unfinished work explicitly rather than assuming that a quiet branch is abandoned.

Use this format in the related issue:

```text
Asset paths: Content/_Main/UI/WBP_MainHUD.uasset
Outgoing owner: JosephDriedger
Incoming owner: Jeffrey-Chou
Branch / PR: <branch or PR link>
Handoff commit: <pushed commit SHA>
Acknowledgements: <outgoing owner and incoming owner>
Status: active | handed back (link merged PR or replacement handoff)
```

## Commit in small pieces

- Start from an updated `main` and use one branch per issue. Install Git LFS (`git lfs install`, then `git lfs pull`) so Unreal opens real assets rather than pointer files. Run `Scripts/setup-git-filters.bat` once per clone to keep the committed engine association consistent.
- Commit one coherent change at a time: for example, one widget update or one map placement pass. Save and test that change before starting the next. Keep unrelated art imports, renames, formatting, and gameplay changes in separate commits.
- Review `git status` and `git diff --stat`, and stage explicit paths instead of blindly staging everything. Saving a map or Blueprint can modify dependent assets; confirm ownership of every changed binary before committing it. Do not commit generated `Saved`, `Intermediate`, or `Binaries` output.
- Describe what changed and why in the commit. Push small, working checkpoints so an owner can hand off an exact revision. In the PR, list the changed shared assets and how to verify them in the editor.
- Move or rename assets through Unreal's Content Browser so references and redirectors stay valid. Coordinate the old path, new path, referencers, and redirector cleanup with their owners as a single change.

## Resolving merge conflicts

1. Stop editing the conflicted asset and contact its current owner. Do not try to text-merge a `.uasset`, `.umap`, or LFS pointer, and do not resolve every binary conflict with a blanket "ours" or "theirs".
2. Preserve both revisions before replacing anything: commit local work before merging, and keep the relevant branch/commit SHAs. If a merge is already conflicted, use a separate worktree or clone to inspect each committed revision; avoid overwriting your only copy. Close Unreal before replacing packages on disk.
3. The owner chooses the base revision, then opens that revision in Unreal and manually reapplies the other change. Blueprint Diff can help compare Blueprints, but it does not remove the need to choose and verify the final saved package. For maps, reapply placements and related external actor/object packages together.
4. Stage only the agreed result, finish the merge, and reopen the affected map/Blueprints. Compile affected Blueprints, check references and redirectors, and run the relevant play-in-editor flow. Have the other contributor confirm their intended change survived before merging the PR.
5. For text files, resolve the conflict normally and review both changes. Recheck asset ownership after syncing so the same binary conflict does not recur.

## Credits

- "Stylized farm objects (mobile game-ready)" by LOLIPOP, from [Fab](https://www.fab.com/listings/7a3d87bd-bf95-4ebe-b48b-ce156993fa01), licensed under [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). Used for the animal pen fences, the farmhand workstation and the shop stall.
- "Animated Farmer - 3D LOW POLY Cubic" by Ursa.Animation, from [Fab](https://www.fab.com/listings/262fde27-6950-4030-b2b7-82892d406471) (Fab Standard License). Used for the player, the shopkeeper and the farmhands.
- Sheep and farming animations by [Quaternius](https://quaternius.com) (CC0).
- "LowPoly Crops Pack" (Nature Crops Pack) by Quaternius, from [OpenGameArt](https://opengameart.org/content/lowpoly-crops-pack) (CC0). Used for the growing crops and the produce on the shop stall.
- Ground textures, grass, weeds, flowers, shrubs, rocks and trees from [Poly Haven](https://polyhaven.com) (CC0).
- Interface panels, buttons and ribbons from "UI Pack - Adventure" by [Kenney](https://kenney.nl/assets/ui-pack-adventure) (CC0).
- Sound effects from "Interface Sounds" and "RPG Audio" by [Kenney](https://kenney.nl/assets/category:Audio) (CC0).
- Sound effects from "100 CC0 SFX #2" and "80 CC0 RPG SFX" by rubberduck, from [OpenGameArt](https://opengameart.org/content/100-cc0-sfx-2) (CC0).
- Birdsong from "Ambient Bird Sounds" by isaiah658 and wind from "wind1" by Luke.RUSTLTD, both from [OpenGameArt](https://opengameart.org/content/ambient-bird-sounds) (CC0). Used for the farm's background loop.
- [Fredoka](https://github.com/google/fonts/tree/main/ofl/fredoka) by the Fredoka Project Authors, licensed under the [SIL Open Font License 1.1](https://openfontlicense.org).

Full source and licence list: `docs/asset-licenses.md`.
