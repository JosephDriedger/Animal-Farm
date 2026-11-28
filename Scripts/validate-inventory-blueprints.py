"""Compile existing player, input-controller, game-mode, HUD, animal and NPC Blueprints in memory.

Use the PythonScript commandlet with PythonScriptPlugin and
EditorScriptingUtilities enabled. This script does not save assets.
"""
import unreal

paths = [
    '/Game/_Main/Blueprints/BP_PlayerCharacter',
    '/Game/_Main/Blueprints/BP_AnimalFarmPlayerController',
    '/Game/_Main/Blueprints/BP_AnimalFarmGameMode',
    '/Game/_Main/UI/WBP_MainHUD',
    '/Game/_Main/Blueprints/Animals/BP_Sheep',
    '/Game/_Main/Blueprints/Animals/BP_AnimalPen',
    '/Game/_Main/Blueprints/NPC/BP_Shopkeeper',
    '/Game/_Main/Character/Hero/Animations/ABP_Bot',
    '/Game/_Main/Character/Farmer/Animations/Locomotion/ABP_Farmer',
]
for path in paths:
    blueprint = unreal.load_asset(path)
    assert isinstance(blueprint, unreal.Blueprint), path
    unreal.BlueprintEditorLibrary.compile_blueprint(blueprint)
    # Compile errors also fail the commandlet through the engine error count.
    unreal.log('INVENTORY_BLUEPRINT_COMPILED: ' + path)
unreal.log('INVENTORY_BLUEPRINTS_VALIDATED: %d existing Blueprints compiled in memory' % len(paths))

# Guard the native inventory keys against existing Enhanced Input bindings.
for name in ('IMC_DefaultActions', 'IMC_GroundMovement'):
    context = unreal.load_asset('/Game/_Main/Input/' + name)
    for mapping in context.get_editor_property('default_key_mappings').get_editor_property('mappings'):
        key = str(mapping.get_editor_property('key').get_editor_property('key_name'))
        assert key not in ('I', 'G'), (name, key, 'conflicts with inventory controls')
        unreal.log('EXISTING_INPUT_MAPPING: ' + key)
