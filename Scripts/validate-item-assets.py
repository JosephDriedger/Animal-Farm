"""Read-only saved-asset checks; negative cases use transient objects."""
import json
import unreal

table = unreal.load_asset('/Game/_Main/Data/DT_Items')
catalog = unreal.load_asset('/Game/_Main/Data/Items/DA_ItemCatalog')
assert isinstance(catalog, unreal.ItemCatalog)
rows = json.loads(unreal.DataTableFunctionLibrary.export_data_table_to_json_string(table))
items = catalog.get_editor_property('items')
assert len(items) == len(rows) == 12
validator = unreal.get_editor_subsystem(unreal.EditorValidatorSubsystem)


def valid(obj):
    return validator.is_object_valid(obj, unreal.DataValidationUsecase.MANUAL)[0]


assert valid(catalog) == unreal.DataValidationResult.VALID
for row in rows:
    item = catalog.find_item(row['ItemID'])
    assert isinstance(item, unreal.ItemDataAsset), row['ItemID']
    assert valid(item) == unreal.DataValidationResult.VALID
    data = item.get_item_data()
    assert str(data.item_id) == row['ItemID']
    assert data.max_stack_size == row['MaxStackSize']
    assert data.buy_price == row['BuyPrice'] and data.sell_price == row['SellPrice']
    assert str(data.display_name) and isinstance(data.icon, unreal.Texture2D)
    assert item.get_editor_property('item_row').data_table == table

for kind, count in ((unreal.ItemType.SEED, 1), (unreal.ItemType.ANIMAL_CRATE, 1),
                    (unreal.ItemType.TOOL, 2), (unreal.ItemType.BUILDING_MATERIAL, 2)):
    assert len(catalog.get_items_by_type(kind)) == count
assert catalog.find_item('NotAnItem') is None
assert catalog.find_item('None') is None

# Row handles stay authoritative even when standalone fallback data disagrees.
scratch = unreal.new_object(unreal.ItemDataAsset)
scratch.set_editor_property('item_row', unreal.DataTableRowHandle(data_table=table, row_name='WheatSeed'))
assert str(scratch.get_item_data().item_id) == 'WheatSeed'
scratch.set_editor_property('item_row', unreal.DataTableRowHandle(data_table=table, row_name='Missing'))
assert valid(scratch) == unreal.DataValidationResult.INVALID
scratch.set_editor_property('item_row', unreal.DataTableRowHandle(row_name='WheatSeed'))
assert valid(scratch) == unreal.DataValidationResult.INVALID
duplicate = unreal.new_object(unreal.ItemCatalog)
duplicate.set_editor_property('items', [items[0], items[0]])
assert valid(duplicate) == unreal.DataValidationResult.INVALID

for name, kind in (('DA_Relic', unreal.ItemType.RELIC), ('DA_EnergyPotion', unreal.ItemType.POTION)):
    legacy = unreal.load_asset('/Game/_Main/Data/' + name)
    assert legacy.get_item_data().item_type == kind
    assert str(legacy.get_item_data().display_name)

unreal.log('ITEM_ASSETS_VALIDATED: 12 saved definitions; categories; table-backed values; '
           'invalid references and duplicate IDs rejected; standalone legacy assets load')
