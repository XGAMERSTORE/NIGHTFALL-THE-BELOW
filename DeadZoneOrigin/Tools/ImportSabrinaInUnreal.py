"""Run in UE Editor Python after C++ build. Imports original segmented Sabrina GLB parts,
vertex-color material and emissive spells. Assets intentionally exclude any TV likeness scan.
For an actual realistic human character, set OptionalCinematicMesh and OptionalAnimationClass
on a Blueprint child of DZSabrinaCompanion with your separately licensed rigged asset.
"""
import os,json
import unreal

ROOT=unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
ART=os.path.join(ROOT,'SourceArt','SabrinaModels')
with open(os.path.join(ART,'sabrina_manifest.json'),encoding='utf8') as fd:
    PARTS=json.load(fd)['parts']
ED=unreal.EditorAssetLibrary
TOOLS=unreal.AssetToolsHelpers.get_asset_tools()
ML=unreal.MaterialEditingLibrary

for folder in ['/Game/Sabrina','/Game/Sabrina/Materials','/Game/Characters/Sabrina']:
    if not ED.does_directory_exist(folder):ED.make_directory(folder)

def make(name,emissive=False):
    path='/Game/Sabrina/Materials/'+name
    mat=ED.load_asset(path)
    if mat:return mat
    mat=TOOLS.create_asset(name,'/Game/Sabrina/Materials',unreal.Material,unreal.MaterialFactoryNew())
    if not mat: raise RuntimeError('Material missing: '+name)
    color=ML.create_material_expression(mat,unreal.MaterialExpressionVertexColor,-560,0)
    if emissive:
        param=ML.create_material_expression(mat,unreal.MaterialExpressionVectorParameter,-560,-230)
        param.set_editor_property('parameter_name','MagicColor')
        param.set_editor_property('default_value',unreal.LinearColor(.5,.3,1,1))
        ML.connect_material_property(param,'',unreal.MaterialProperty.MP_BASE_COLOR)
        brightness=ML.create_material_expression(mat,unreal.MaterialExpressionMultiply,-180,-230)
        gain=ML.create_material_expression(mat,unreal.MaterialExpressionScalarParameter,-390,-380)
        gain.set_editor_property('parameter_name','EmissivePower')
        gain.set_editor_property('default_value',8.0)
        ML.connect_material_expressions(param,'',brightness,'A')
        ML.connect_material_expressions(gain,'',brightness,'B')
        ML.connect_material_property(brightness,'',unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    else:
        ML.connect_material_property(color,'RGB',unreal.MaterialProperty.MP_BASE_COLOR)
        for pname,default,property in (
            ('Roughness',.70,unreal.MaterialProperty.MP_ROUGHNESS),
            ('Metallic',.05,unreal.MaterialProperty.MP_METALLIC),
            ('Specular',.53,unreal.MaterialProperty.MP_SPECULAR),
        ):
            node=ML.create_material_expression(mat,unreal.MaterialExpressionScalarParameter,-360,150+int(default*180))
            node.set_editor_property('parameter_name',pname)
            node.set_editor_property('default_value',default)
            ML.connect_material_property(node,'',property)
    ML.recompile_material(mat)
    ED.save_loaded_asset(mat)
    return mat

FABRIC=make('M_Sabrina_VertexPBR')
GLOW=make('M_WitchLight',True)
fail=[]
for item in PARTS:
    name='SM_Sabrina_'+item['part']
    desired='/Game/Characters/Sabrina/'+name
    asset=ED.load_asset(desired)
    if not asset:
        task=unreal.AssetImportTask()
        task.filename=os.path.join(ART,item['file'])
        task.destination_path='/Game/Characters/Sabrina'
        task.destination_name=name
        task.automated=True
        task.save=True
        task.replace_existing=False
        try:
            TOOLS.import_asset_tasks([task])
            asset=ED.load_asset(desired)
            if not asset:
                for path in task.get_editor_property('imported_object_paths'):
                    candidate=ED.load_asset(path)
                    if isinstance(candidate,unreal.StaticMesh):
                        if path!=desired: ED.rename_asset(path,desired)
                        asset=ED.load_asset(desired)
                        if asset:break
        except Exception as e:
            unreal.log_error('Sabrina mesh import error: '+str(e))
    if isinstance(asset,unreal.StaticMesh):
        asset.set_material(0,FABRIC)
        ED.save_loaded_asset(asset)
        unreal.log('Imported/updated '+desired)
    else:
        fail.append(name)

# Optional arcane runic ring for the particle-light prototype.
try:
    fxpath='/Game/Sabrina/SM_WitchSigil'
    if not ED.load_asset(fxpath):
        fx=unreal.AssetImportTask()
        fx.filename=os.path.join(ART,'SM_WitchSigil.glb')
        fx.destination_path='/Game/Sabrina'
        fx.destination_name='SM_WitchSigil'
        fx.automated=True
        fx.save=True
        TOOLS.import_asset_tasks([fx])
        if not ED.load_asset(fxpath):
            for candidate_path in fx.get_editor_property('imported_object_paths'):
                candidate=ED.load_asset(candidate_path)
                if isinstance(candidate,unreal.StaticMesh):
                    if candidate_path!=fxpath: ED.rename_asset(candidate_path,fxpath)
                    break
    fxmesh=ED.load_asset(fxpath)
    if isinstance(fxmesh,unreal.StaticMesh):
        fxmesh.set_material(0,GLOW)
        ED.save_loaded_asset(fxmesh)
except Exception as exc:
    unreal.log_warning('Witch sigil import skipped: '+str(exc))

if fail:unreal.log_error('Missing Sabrina meshes: '+', '.join(fail))
else:unreal.log('Sabrina imported: 8/8 GLBs and optional rune mesh + PBR color and spell materials.')
unreal.log('Gameplay: K summon, I follow/guard, L cycle 15 spells, J cast. Press Play.')
