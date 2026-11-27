"""Compile existing player, input-controller, loot and HUD Blueprints in memory.

Use the PythonScript commandlet with PythonScriptPlugin and
EditorScriptingUtilities enabled. This script does not save assets.
"""
import unreal

paths = [
    '/Game/_Main/Blueprints/BP_PlayerCharacter',
    '/Game/_Main/Blueprints/BP_Lecture8552PlayerController',
    '/Game/_Main/Blueprints/BP_Lecture8552GameMode',
    '/Game/_Main/Blueprints/BP_Crate',
    '/Game/_Main/Blueprints/BP_Safe',
    '/Game/_Main/UI/WBP_ItemSlot',
    '/Game/_Main/UI/WBP_MainHUD',
]
for path in paths:
    blueprint = unreal.load_asset(path)
    assert isinstance(blueprint, unreal.Blueprint), path
    unreal.BlueprintEditorLibrary.compile_blueprint(blueprint)
    # Compile errors also fail the commandlet through the engine error count.
    unreal.log('INVENTORY_BLUEPRINT_COMPILED: ' + path)
unreal.log('INVENTORY_BLUEPRINTS_VALIDATED: seven existing Blueprints compiled in memory')

# Guard the native inventory keys against existing Enhanced Input bindings.
for name in ('IMC_DefaultActions', 'IMC_GroundMovement', 'IMC_FlyingMovement'):
    context = unreal.load_asset('/Game/_Main/Input/' + name)
    for mapping in context.get_editor_property('default_key_mappings').get_editor_property('mappings'):
        key = str(mapping.get_editor_property('key').get_editor_property('key_name'))
        assert key not in ('I', 'G'), (name, key, 'conflicts with inventory controls')
        unreal.log('EXISTING_INPUT_MAPPING: ' + key)
