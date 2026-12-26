"""Import 7 original hard-surface vehicle and defense models as static meshes in UE Editor.
Run inside Unreal Editor Python. GLB import requires built-in Interchange glTF support.
"""
import json,os
import unreal
ROOT=unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
ART=os.path.join(ROOT,'SourceArt','VehicleModels')
with open(os.path.join(ART,'vehicle_manifest.json'),'r',encoding='utf-8') as f:
    MODELS=json.load(f)['models']
EDITOR=unreal.EditorAssetLibrary
TOOLS=unreal.AssetToolsHelpers.get_asset_tools()
MATLIB=unreal.MaterialEditingLibrary
if not EDITOR.does_directory_exist('/Game/Vehicles'):
    EDITOR.make_directory('/Game/Vehicles')
if not EDITOR.does_directory_exist('/Game/Vehicles/Materials'):
    EDITOR.make_directory('/Game/Vehicles/Materials')
mat_path='/Game/Vehicles/Materials/M_Vehicle_VertexPBR'
mat=EDITOR.load_asset(mat_path)
if not mat:
    mat=TOOLS.create_asset('M_Vehicle_VertexPBR','/Game/Vehicles/Materials',unreal.Material,unreal.MaterialFactoryNew())
    if not mat:raise RuntimeError('Could not create vehicle master material')
    vertex=MATLIB.create_material_expression(mat,unreal.MaterialExpressionVertexColor,-520,0)
    MATLIB.connect_material_property(vertex,'RGB',unreal.MaterialProperty.MP_BASE_COLOR)
    metal=MATLIB.create_material_expression(mat,unreal.MaterialExpressionScalarParameter,-370,220)
    metal.set_editor_property('parameter_name','Metallic')
    metal.set_editor_property('default_value',.32)
    MATLIB.connect_material_property(metal,'',unreal.MaterialProperty.MP_METALLIC)
    rough=MATLIB.create_material_expression(mat,unreal.MaterialExpressionScalarParameter,-370,350)
    rough.set_editor_property('parameter_name','Roughness')
    rough.set_editor_property('default_value',.58)
    MATLIB.connect_material_property(rough,'',unreal.MaterialProperty.MP_ROUGHNESS)
    MATLIB.recompile_material(mat)
    EDITOR.save_loaded_asset(mat)
failed=[]
for e in MODELS:
    name='SM_'+e['name']; destination='/Game/Vehicles/'+name
    asset=EDITOR.load_asset(destination)
    if not isinstance(asset,unreal.StaticMesh):
        task=unreal.AssetImportTask()
        task.filename=os.path.join(ART,e['file'])
        task.destination_path='/Game/Vehicles'
        task.destination_name=name
        task.automated=True
        task.save=True
        task.replace_existing=False
        try:
            TOOLS.import_asset_tasks([task])
            asset=EDITOR.load_asset(destination)
            if not isinstance(asset,unreal.StaticMesh):
                for path in task.get_editor_property('imported_object_paths'):
                    possible=EDITOR.load_asset(path)
                    if isinstance(possible,unreal.StaticMesh) and EDITOR.rename_asset(path,destination):
                        asset=EDITOR.load_asset(destination)
                        break
        except Exception as exc:
            unreal.log_error('GLB import error '+name+': '+str(exc))
    if isinstance(asset,unreal.StaticMesh):
        asset.set_material(0,mat)
        EDITOR.save_loaded_asset(asset)
        unreal.log('Vehicle art ready: '+destination)
    else:
        failed.append(name)
if failed:
    unreal.log_warning('Could not import: '+', '.join(failed))
else:
    unreal.log('All 7 vehicle/defense assets imported; restart PIE to see them.')
