# Item definitions

`/Game/_Main/Data/Items/DA_ItemCatalog` holds the 29 `UItemDataAsset` definitions. Use **Find Item** with a stable ID or **Get Items By Type** to obtain a canonical asset for inventory, shop, player, and tile systems.

| Category | IDs | Maximum stack |
| --- | --- | --- |
| Seeds | WheatSeed, CarrotSeed, PotatoSeed | 99 |
| Animal crates | SheepCrate, CowCrate | 1 |
| Tools | Hoe, WateringCan | 1 |
| Building materials | Wood, Stone | 99 |
| Crops, animals, products | Wheat, Carrot, Potato, Sheep, Cow, Wool, Milk | 99, 99, 99, 1, 1, 99, 99 |
| Goods | Flour, Cheese, Cloth | 99 |
| Building blueprints | BarnBlueprint, WarehouseBlueprint, ShippingCartBlueprint, MillBlueprint, CheesePressBlueprint, LoomBlueprint, FeedTroughBlueprint, SprinklerBlueprint, FarmhandWorkstationBlueprint, GreenhouseBlueprint | 1 |

Every farm definition references a row in `DT_Items`. Call **Get Item Data** (`GetItemData()` in C++) to read its type, icon, stack limit, prices, and text. Editing the table updates gameplay reads immediately; the assets do not maintain a second copy of balance data. The standalone `ItemData` field is the fallback for assets with an empty row handle. A broken row handle is invalid and returns empty data instead of using the fallback. Existing C++ consumers now use the accessor. Blueprint consumers of farm definitions should do the same.

The starter species, prices, and stack limits remain provisional. Icons are the `T_Icon_<ItemID>` textures in `/Game/_Main/UI/Icons`; their SVG and PNG sources are in `Art/Icons`. Reimport the PNG after editing to update a texture. Plant growth, animal spawning, and tool effects belong to their gameplay systems; use `ItemID` and `ItemType` to dispatch those actions.

To add an item, add and validate its row in `DT_Items`, update its CSV, then run `Scripts/create-item-assets.py` using the command below. This explicit authoring script creates or updates `DA_<ItemID>` assets and rebuilds the catalog's references. It does not delete assets removed from the table; remove obsolete definitions through the editor after checking references. Commit the table, CSV, definitions, and catalog together. The catalog's hard references keep the definitions reachable when a runtime asset references the catalog; assign it to your shop/gameplay Blueprint or include its directory in packaging settings if loading only by path.

```powershell
& '<Engine>/Engine/Binaries/Win64/UnrealEditor-Cmd.exe' '<Project>/AnimalFarm.uproject' '-EnablePlugins=PythonScriptPlugin,EditorScriptingUtilities,DataValidation' -run=pythonscript '-script=<Project>/Scripts/create-item-assets.py' -unattended -nullrhi -nosplash
```

After building `AnimalFarmEditor`, substitute `validate-item-assets.py` to verify saved assets in a fresh process. The validator reads the saved catalog, checks all definitions, categories, stack limits and textures against the table, rejects broken references and duplicate IDs with transient objects, and loads legacy assets. Run `validate-item-data.py` as well to check CSV/table synchronization.
