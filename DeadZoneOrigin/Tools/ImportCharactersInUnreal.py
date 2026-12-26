"""DEAD ZONE: ORIGIN — Import authored GLB segmented characters and apply PBR vertex-color materials.

Run in Unreal Engine 5.8 Editor via Tools -> Execute Python Script.
Prerequisite: HorrorGame C++ project opened and built in editor.
Uses native Interchange glTF/GLB import support; imports one StaticMesh per source file.
"""
import os
import json
import unreal

ROOT = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
ART = os.path.join(ROOT, 'SourceArt', 'CharacterModels')
MANIFEST = os.path.join(ART, 'character_manifest.json')
if not os.path.isfile(MANIFEST):
    raise RuntimeError('Missing CharacterModels manifest. Run Tools/GenerateCharacterModels.py outside Unreal first.')
with open(MANIFEST, 'r', encoding='utf-8') as f:
    MODELS = json.load(f)['parts']

EDITOR = unreal.EditorAssetLibrary
TOOLS = unreal.AssetToolsHelpers.get_asset_tools()
MATLIB = unreal.MaterialEditingLibrary

def ensure_folder(folder):
    if not EDITOR.does_directory_exist(folder):
        EDITOR.make_directory(folder)

def connect_parameter(master, name, value, output):
    node=MATLIB.create_material_expression(master, unreal.MaterialExpressionScalarParameter, -300, output*180)
    node.set_editor_property('parameter_name',name)
    node.set_editor_property('default_value',value)
    MATLIB.connect_material_property(node,'', output)
    return node

def make_master(name, channel, glow):
    path = '/Game/Characters/Materials/' + name
    material = EDITOR.load_asset(path)
    if material:
        return material
    material = TOOLS.create_asset(name, '/Game/Characters/Materials', unreal.Material, unreal.MaterialFactoryNew())
    if not material:
        raise RuntimeError('Could not create material '+name)
    vertex = MATLIB.create_material_expression(material, unreal.MaterialExpressionVertexColor, -580, 0)
    MATLIB.connect_material_property(vertex, 'RGB', unreal.MaterialProperty.MP_BASE_COLOR)
    rough = MATLIB.create_material_expression(material, unreal.MaterialExpressionScalarParameter, -500, 275)
    rough.set_editor_property('parameter_name','Roughness')
    rough.set_editor_property('default_value',.87)
    MATLIB.connect_material_property(rough,'',unreal.MaterialProperty.MP_ROUGHNESS)
    metal = MATLIB.create_material_expression(material, unreal.MaterialExpressionScalarParameter, -500, 420)
    metal.set_editor_property('parameter_name','Metallic')
    metal.set_editor_property('default_value',.035)
    MATLIB.connect_material_property(metal,'',unreal.MaterialProperty.MP_METALLIC)
    # Eye infections glow red; cyan status lamps on the survivor have another channel mask.
    subtract=MATLIB.create_material_expression(material, unreal.MaterialExpressionSubtract,-330,-240)
    if channel=='red':
        MATLIB.connect_material_expressions(vertex,'R',subtract,'A')
        MATLIB.connect_material_expressions(vertex,'G',subtract,'B')
    else:
        MATLIB.connect_material_expressions(vertex,'G',subtract,'A')
        MATLIB.connect_material_expressions(vertex,'R',subtract,'B')
    clamp=MATLIB.create_material_expression(material,unreal.MaterialExpressionClamp,-180,-230)
    clamp.set_editor_property('min_default',0.0)
    clamp.set_editor_property('max_default',1.0)
    MATLIB.connect_material_expressions(subtract,'',clamp,'Input')
    tint=MATLIB.create_material_expression(material,unreal.MaterialExpressionVectorParameter,-350,-400)
    tint.set_editor_property('parameter_name','GlowColor')
    tint.set_editor_property('default_value',unreal.LinearColor(*glow,1.0))
    mult=MATLIB.create_material_expression(material,unreal.MaterialExpressionMultiply,35,-215)
    MATLIB.connect_material_expressions(clamp,'',mult,'A')
    MATLIB.connect_material_expressions(tint,'',mult,'B')
    MATLIB.connect_material_property(mult,'',unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    MATLIB.recompile_material(material)
    EDITOR.save_loaded_asset(material)
    return material

ensure_folder('/Game/Characters')
ensure_folder('/Game/Characters/Materials')
MAT_SURVIVOR = make_master('M_Survivor_RemasterPBR','cyan',(0.01,.09,.08))
MAT_INFECTED = make_master('M_Infected_RemasterPBR','red',(.15,.015,.012))
MAT_WEAPON = MAT_SURVIVOR

failed=[]
imported=0
for entry in MODELS:
    creature=entry['character']
    expected='SM_%s_%s'%(creature, entry['part'])
    destination='/Game/Characters/'+creature
    full_path=destination+'/'+expected
    ensure_folder(destination)
    asset=EDITOR.load_asset(full_path)
    # Import the new geometry over existing low-quality meshes as well.
    task=unreal.AssetImportTask()
    task.filename=os.path.join(ART,entry['file'])
    task.destination_path=destination
    task.destination_name=expected
    task.automated=True
    task.save=True
    task.replace_existing=True
    try:
        TOOLS.import_asset_tasks([task])
        asset=EDITOR.load_asset(full_path)
        if not asset:
            # A GLB may import with the internal mesh name rather than destination_name.
            for object_path in task.get_editor_property('imported_object_paths'):
                attempt=EDITOR.load_asset(object_path)
                if isinstance(attempt,unreal.StaticMesh):
                    if EDITOR.rename_asset(object_path, full_path):
                        asset=EDITOR.load_asset(full_path)
                        break
                    unreal.log_warning('GLB mesh needs manual rename: '+object_path+' -> '+full_path)
    except Exception as exc:
        unreal.log_error('Failed '+expected+': '+str(exc))
    if isinstance(asset,unreal.StaticMesh):
        mat=MAT_INFECTED if creature not in ('Survivor','Weapon') else MAT_SURVIVOR
        asset.set_material(0,mat)
        EDITOR.save_loaded_asset(asset)
        imported+=1
        unreal.log('Character mesh ready: '+full_path)
    else:
        failed.append(expected)
        unreal.log_error('Character mesh not imported: '+expected)

unreal.log('DEAD ZONE character import: %d/%d meshes ready.'%(imported,len(MODELS)))
if failed:
    unreal.log_warning('Unimported meshes (try drag & drop GLBs via Interchange): '+', '.join(failed))
else:
    unreal.log('All character parts ready. Press Play. Press V to switch between over-shoulder and FPS cameras.')
