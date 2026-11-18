# Item and price data

Open `Content/_Main/Data/DT_Items` in Unreal's Content Browser. This Data Table uses the native `FItemData` row structure (`ItemData` in the editor), which is also used by the existing `UItemDataAsset` assets. Buy price, sell price, maximum stack size, and icon are editable directly in the table without recompiling C++.

The initial catalog covers seeds, baby animal crates, grown crops/animals, animal products, tools, building materials, and building blueprints from the [game design document](https://docs.google.com/document/d/1-y4kWTthXlSRrRjEApCw7S_EydUUxaAYT0Y1k2gzilo/edit). Wheat and sheep are example content; the document does not prescribe particular species, prices, or stack sizes. All starting values are provisional playtest values. Farm item icons are the `T_Icon_<ItemID>` textures in `/Game/_Main/UI/Icons` (UI texture group, no mipmaps); their SVG and PNG sources are in `Art/Icons`.

## Editing and importing

1. Open the table and select a row to edit it in the Row Editor. Add, duplicate, or remove rows using the table toolbar. Keep each row name equal to its `ItemID`; use stable identifiers such as `WheatSeed` so saved games and future item lookups do not depend on display text.
2. Set `BuyPrice` and `SellPrice` in whole currency units **per item**, and `MaxStackSize` to at least 1. A price of 0 represents a free item; shop availability belongs to shop stock, so a zero buy price does not itself mean "not sold." Tools and animal crates currently have a stack size of 1.
3. Assign a texture to `Icon` with the asset picker. `DisplayName` and `Description` are player-facing text. `ItemType` groups items by purpose. `RestoreAmount` remains for the existing potion behavior; farm rows leave it at 0.
4. Save the asset and use **Asset Actions > Validate Assets**. Validation rejects missing IDs/names/icons, negative prices, and stack sizes below 1, including values brought in from an import.
5. After editing in Unreal, export the table as CSV and update the adjacent `Content/_Main/Data/DT_Items.csv` in the same commit. Alternatively, edit that CSV first and choose **Reimport** on `DT_Items`, inspect the result, validate, and save. Reimport replaces table rows, so first export any editor changes you want to keep. Keep the CSV and saved `.uasset` synchronized.

If recreating the table, import `DT_Items.csv` into `/Game/_Main/Data`, choose **DataTable**, and select **ItemData** as the row type. The first CSV column (`Name`, or `---` in Unreal's CSV exports) supplies the row key; `ItemID` is the matching stable item identifier. Source control tracks both the readable balance data and the native asset for immediate editor use.

## Using the data

In Blueprints, use **Get Data Table Row** with `DT_Items` and a row name, check **Row Found**, then break the returned `ItemData` struct. C++ can use `UDataTable::FindRow<FItemData>`. Prices and stack limits belong to the row rather than shop or inventory code.

The existing relic/potion enum entries retain their order and the existing `UItemDataAsset::ItemData` fields remain available. Existing data assets receive safe defaults (prices 0, stack size 1) for the new fields. The current inventory still stores individual data-asset references; this issue supplies the catalog, not stack management or shop transactions. Future systems should read the table by stable item ID instead of copying its prices into code or maintaining a second set of balance values in individual data assets.

## Editor verification

For an automated check after building `AnimalFarmEditor`, run (substitute your engine and project paths):

```powershell
& '<Engine>/Engine/Binaries/Win64/UnrealEditor-Cmd.exe' '<Project>/AnimalFarm.uproject' '-EnablePlugins=PythonScriptPlugin,EditorScriptingUtilities,DataValidation' -run=pythonscript '-script=<Project>/Scripts/validate-item-data.py' -unattended -nullrhi -nosplash
```

The script compares the saved table against the CSV, loads all referenced textures, checks a CSV export/import round trip and invalid imports using a transient table, and loads the existing relic/potion assets. It does not modify saved assets.

- Open `DT_Items`; confirm all 12 rows, their icons, prices, and stack sizes appear.
- Change a price and stack size, save, close, and reopen the table. Confirm the values persist; export the CSV if keeping the change.
- Validate the table. Check that a temporary CSV with a negative price or zero stack size fails validation after import, then restore the original data.
- Open the existing `DA_Relic` and `DA_EnergyPotion` assets and play the existing pickup/inventory flow to check compatibility. Existing items should still show their icons and potion use should still restore energy.
