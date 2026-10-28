"""Explicit authoring command: create/update catalog assets from DT_Items.

Run via UnrealEditor-Cmd -run=pythonscript -script=<this file> with
PythonScriptPlugin and EditorScriptingUtilities enabled. This writes assets.
"""
import json
import unreal

table = unreal.load_asset('/Game/_Main/Data/DT_Items')
assert isinstance(table, unreal.DataTable)
rows = json.loads(unreal.DataTableFunctionLibrary.export_data_table_to_json_string(table))
tools = unreal.AssetToolsHelpers.get_asset_tools()
folder = '/Game/_Main/Data/Items'


def asset(name, cls):
    path = folder + '/' + name
    result = unreal.load_asset(path) if unreal.EditorAssetLibrary.does_asset_exist(path) else None
    if result is None:
        factory = unreal.DataAssetFactory()
        factory.set_editor_property('data_asset_class', cls)
        result = tools.create_asset(name, folder, cls, factory)
    assert isinstance(result, cls), path
    return result


items = []
for row in rows:
    assert row['Name'] == row['ItemID']
    item = asset('DA_' + row['ItemID'], unreal.ItemDataAsset)
    item.set_editor_property('item_row', unreal.DataTableRowHandle(data_table=table, row_name=row['Name']))
    assert unreal.EditorAssetLibrary.save_loaded_asset(item, only_if_is_dirty=False)
    items.append(item)

catalog = asset('DA_ItemCatalog', unreal.ItemCatalog)
catalog.set_editor_property('items', items)
assert unreal.EditorAssetLibrary.save_loaded_asset(catalog, only_if_is_dirty=False)
unreal.log('ITEM_ASSETS_CREATED: ' + str(len(items)) + ' definitions and DA_ItemCatalog')
