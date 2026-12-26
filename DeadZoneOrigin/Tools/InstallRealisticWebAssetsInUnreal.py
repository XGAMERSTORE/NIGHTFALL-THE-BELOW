"""ONE-CLICK UE5.8: Tools > Execute Python Script > this file.

1. Fetches REAL CC0 models and PBR maps from Poly Haven, on YOUR Windows machine.
2. Imports FBX as UStaticMesh at the object paths referenced by C++.
3. Builds PBR materials for world terrain, cities, rocks, road, beach.
4. Save. Restart Play-in-Editor to display replacements.

Real downloaded content is NOT included in the distribution ZIP: this tool will
obtain it from its legitimate source using HTTPS and the Poly Haven public API.
"""
import os
import sys
import traceback
import unreal

project = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
sys.path.insert(0,os.path.join(project,'Tools'))
from DownloadPolyHavenAssets import fetch_all

log = unreal.log
log('DEAD ZONE | Powered by Poly Haven — CC0 models and PBR materials')
report=fetch_all(project, logger=log)
asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
editor = unreal.EditorAssetLibrary
materials = unreal.MaterialEditingLibrary

for folder in ('/Game/Production','/Game/Production/Environment','/Game/Production/Materials','/Game/Production/Textures'):
    if not editor.does_directory_exist(folder):
        editor.make_directory(folder)


def import_texture(path, destination_name):
    expected='/Game/Production/Textures/'+destination_name
    if editor.does_asset_exist(expected):
        tex=editor.load_asset(expected)
        if isinstance(tex,unreal.Texture2D):
            return tex
    task=unreal.AssetImportTask()
    task.filename=path
    task.destination_path='/Game/Production/Textures'
    task.destination_name=destination_name
    task.automated=True
    task.replace_existing=True
    task.save=True
    asset_tools.import_asset_tasks([task])
    asset=editor.load_asset(expected)
    if not isinstance(asset,unreal.Texture2D):
        raise RuntimeError('Texture import failed: '+expected)
    return asset


def import_model(path, destination_name):
    destination='/Game/Production/Environment'
    expected=destination+'/'+destination_name
    if editor.does_asset_exist(expected):
        loaded=editor.load_asset(expected)
        if isinstance(loaded,unreal.StaticMesh):
            log('Already imported: '+expected)
            return loaded
    task=unreal.AssetImportTask()
    task.filename=path
    task.destination_path=destination
    task.destination_name=destination_name
    task.automated=True
    task.replace_existing=True
    task.save=True
    opts=unreal.FbxImportUI()
    opts.set_editor_property('import_mesh',True)
    opts.set_editor_property('import_as_skeletal',False)
    opts.set_editor_property('mesh_type_to_import',unreal.FBXImportType.FBXIT_STATIC_MESH)
    opts.set_editor_property('import_materials',True)
    opts.set_editor_property('import_textures',True)
    try:
        settings=opts.get_editor_property('static_mesh_import_data')
        settings.set_editor_property('combine_meshes',True)
        settings.set_editor_property('generate_lightmap_u_vs',True)
    except Exception:
        pass
    task.options=opts
    asset_tools.import_asset_tasks([task])
    mesh=editor.load_asset(expected)
    if isinstance(mesh,unreal.StaticMesh):
        return mesh
    paths=list(task.imported_object_paths or [])
    for path_in_editor in paths:
        candidate=editor.load_asset(path_in_editor)
        if isinstance(candidate,unreal.StaticMesh):
            desired=expected
            if editor.rename_asset(path_in_editor,desired):
                return editor.load_asset(desired)
            log('WARNING: could not rename %s to %s' % (path_in_editor,desired))
            break
    raise RuntimeError('Imported model not found at '+expected+'; check Output Log')


def build_pbr_material(name, maps):
    path='/Game/Production/Materials/M_Prod_'+name
    existing=editor.load_asset(path)
    if existing:
        return existing
    material=asset_tools.create_asset('M_Prod_'+name, '/Game/Production/Materials', unreal.Material, unreal.MaterialFactoryNew())
    if not material:
        raise RuntimeError('Could not create material for '+name)
    for key, material_prop, y in (
        ('A',unreal.MaterialProperty.MP_BASE_COLOR,0),
        ('N',unreal.MaterialProperty.MP_NORMAL,180),
        ('R',unreal.MaterialProperty.MP_ROUGHNESS,360),
    ):
        if key not in maps: continue
        tex=import_texture(maps[key], 'T_Prod_%s_%s'%(name,key))
        if key in ('N','R'):
            tex.set_editor_property('srgb',False)
        if key=='N':
            try:
                tex.set_editor_property('compression_settings',unreal.TextureCompressionSettings.TC_NORMALMAP)
            except Exception:
                pass
            # Poly Haven assets with nor_gl use OpenGL green-channel orientation.
            if maps.get('_normal_is_gl'):
                try: tex.set_editor_property('flip_green_channel',True)
                except Exception: pass
        editor.save_loaded_asset(tex)
        node=materials.create_material_expression(material,unreal.MaterialExpressionTextureSample,-450,y)
        node.set_editor_property('texture',tex)
        if key=='N':
            node.set_editor_property('sampler_type',unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
            materials.connect_material_property(node,'RGB',material_prop)
        elif key=='R':
            materials.connect_material_property(node,'R',material_prop)
        else:
            materials.connect_material_property(node,'RGB',material_prop)
    materials.recompile_material(material)
    editor.save_loaded_asset(material)
    return material

pass_models=0
pass_materials=0
for label, mesh in report['models'].items():
    try:
        import_model(mesh['path'],label)
        pass_models+=1
        log('OK — production mesh '+label)
    except Exception as exc:
        unreal.log_error('DEAD ZONE model %s: %s'%(label,exc))
        unreal.log_error(traceback.format_exc())

for label, files in report['textures'].items():
    try:
        build_pbr_material(label,files)
        pass_materials+=1
        log('OK — PBR '+label)
    except Exception as exc:
        unreal.log_error('DEAD ZONE material %s: %s'%(label,exc))
        unreal.log_error(traceback.format_exc())

log('DEAD ZONE | External REAL meshes %d/5; PBR material sets %d/6.'%(pass_models,pass_materials))
log('Restart PIE after import. Old cone/cube actors are fallbacks if any model failed.\n'
    'See SourceArt/PolyHavenDownloads/DOWNLOAD_REPORT.json for exact downloads and errors.')
