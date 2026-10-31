"""Run with UnrealEditor-Cmd -run=pythonscript -script=<this file>.

Enable PythonScriptPlugin, EditorScriptingUtilities, and DataValidation on the
command line. Validation only reads project assets; invalid imports use a
transient table and never overwrite the catalog.
"""

import csv
import io
import json
from pathlib import Path

import unreal


root = Path(unreal.Paths.project_dir())
source = root / "Content/_Main/Data/DT_Items.csv"
with source.open(newline="", encoding="utf-8-sig") as stream:
    reader = csv.DictReader(stream)
    expected = list(reader)
    # Unreal's CSV exporter labels the first (row-key) column "---" by default.
    key_column = reader.fieldnames[0]
    if key_column != "Name":
        for row in expected:
            row["Name"] = row.pop(key_column)

table = unreal.load_asset("/Game/_Main/Data/DT_Items")
assert isinstance(table, unreal.DataTable), "Missing DT_Items Data Table"
library = unreal.DataTableFunctionLibrary
rows = json.loads(library.export_data_table_to_json_string(table))
assert len(rows) == len(expected) and rows, "CSV and saved table row counts differ"
expected_by_name = {row["Name"]: row for row in expected}
assert len(expected_by_name) == len(expected), "Duplicate CSV row names"
assert {row["Name"] for row in rows} == set(expected_by_name)


def source_text(value):
    # Unreal exports localized FText as a macro with namespace/key/source strings.
    for prefix in ("NSLOCTEXT(", "LOCTEXT(", "INVTEXT("):
        if value.startswith(prefix) and value.endswith(")"):
            return json.loads("[" + value[len(prefix):-1] + "]")[-1]
    return value


def object_path(value):
    return value.split("'")[1] if "'" in value else value


for actual in rows:
    wanted = expected_by_name[actual["Name"]]
    assert actual["ItemID"] == wanted["ItemID"] == actual["Name"]
    for prop in ("DisplayName", "Description", "ItemType"):
        assert source_text(actual[prop]) == source_text(wanted[prop]), (actual["Name"], prop)
    for prop in ("BuyPrice", "SellPrice", "MaxStackSize"):
        assert actual[prop] == int(wanted[prop]), (actual["Name"], prop)
    assert actual["RestoreAmount"] == float(wanted["RestoreAmount"])
    assert object_path(wanted["Icon"]) == object_path(actual["Icon"])
    assert isinstance(unreal.load_asset(object_path(wanted["Icon"])), unreal.Texture2D)

validator = unreal.get_editor_subsystem(unreal.EditorValidatorSubsystem)


def validate(asset):
    return validator.is_object_valid(asset, unreal.DataValidationUsecase.MANUAL)


result, errors, warnings = validate(table)
assert result == unreal.DataValidationResult.VALID, (result, errors, warnings)

# CSV imports bypass editor clamps; ensure validation catches each invalid value.
scratch = unreal.new_object(unreal.DataTable)
row_struct = library.get_data_table_row_struct(table)
exported = library.export_data_table_to_csv_string(table)
assert library.fill_data_table_from_csv_string(scratch, exported, row_struct)
assert json.loads(library.export_data_table_to_json_string(scratch)) == rows, "CSV round trip changed data"
for prop, value, message in (
    ("BuyPrice", "-1", "non-negative"),
    ("SellPrice", "-1", "non-negative"),
    ("MaxStackSize", "0", "at least one"),
    ("ItemID", "None", "must not be empty"),
    ("DisplayName", "", "must not be empty"),
    ("Icon", "None", "must be assigned"),
):
    invalid = dict(expected[0])
    # Put the row-key column first even when normalizing an exported CSV header.
    invalid = {"Name": invalid.pop("Name"), **invalid}
    invalid[prop] = value
    buffer = io.StringIO()
    writer = csv.DictWriter(buffer, fieldnames=list(invalid))
    writer.writeheader()
    writer.writerow(invalid)
    assert library.fill_data_table_from_csv_string(scratch, buffer.getvalue(), row_struct)
    result, errors, warnings = validate(scratch)
    assert result == unreal.DataValidationResult.INVALID, (prop, result)
    assert any(message in str(error) for error in errors), (prop, errors)

# Loading old assets checks that native row changes preserve their serialized data.
for name, item_type in (("DA_Relic", unreal.ItemType.RELIC),
                        ("DA_EnergyPotion", unreal.ItemType.POTION)):
    asset = unreal.load_asset("/Game/_Main/Data/" + name)
    assert isinstance(asset, unreal.ItemDataAsset), name
    data = asset.get_editor_property("item_data")
    assert data.item_type == item_type, name
    assert data.buy_price == data.sell_price == 0, name
    assert data.max_stack_size == 1, name
    assert str(data.display_name), name

unreal.log("ITEM_DATA_VALIDATED: saved catalog matches CSV; icons resolve; "
           "CSV round trip preserves data; six invalid imports rejected; "
           "legacy item assets load")
