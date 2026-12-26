"""D15 original-style CC0 witch importer; leaves D13 unchanged."""
from pathlib import Path
import unreal

SRC=Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))/'SourceArt'/'D15Witch'
DEST='/Game/Production/Characters/WitchD15'
FILES={'SK_Witch':'Witch.fbx','A_WitchIdle':'Witch_Idle.fbx','A_WitchWalk':'Witch_Walk.fbx','A_WitchRun':'Witch_Run.fbx','A_WitchCast':'Witch_Cast.fbx'}

def log(msg): unreal.log('[D15 WITCH] '+msg)
def fail(msg): unreal.log_error('[D15 WITCH] '+msg)
def load(key): return unreal.EditorAssetLibrary.load_asset(DEST+'/'+key)

def import_one(name, file, skeleton=None):
    is_anim=name.startswith('A_')
    expected=unreal.AnimSequence if is_anim else unreal.SkeletalMesh
    existing=load(name)
    if existing:
        if isinstance(existing,expected):
            log(name+' exists; leaving unchanged')
            return existing
        fail(name+' exists but has wrong type')
        return None
    if not file.exists():
        fail('Missing: '+str(file));return None
    opts=unreal.FbxImportUI()
    opts.set_editor_property('import_as_skeletal',True)
    opts.set_editor_property('import_mesh',not is_anim)
    opts.set_editor_property('import_animations',is_anim)
    opts.set_editor_property('mesh_type_to_import',unreal.FBXImportType.FBXIT_ANIMATION if is_anim else unreal.FBXImportType.FBXIT_SKELETAL_MESH)
    if skeleton: opts.set_editor_property('skeleton',skeleton)
    if not is_anim:
        opts.set_editor_property('import_materials',False)
        opts.set_editor_property('import_textures',False)
    task=unreal.AssetImportTask()
    task.set_editor_property('filename',str(file))
    task.set_editor_property('destination_path',DEST)
    task.set_editor_property('destination_name',name)
    task.set_editor_property('automated',True)
    task.set_editor_property('save',True)
    task.set_editor_property('replace_existing',False)
    task.set_editor_property('options',opts)
    before=set(unreal.EditorAssetLibrary.list_assets(DEST,recursive=True,include_folder=False))
    try: unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    except Exception as exc:
        fail(name+' import failed: '+str(exc));return None
    obj=load(name)
    if isinstance(obj,expected):return obj
    imported=list(task.get_editor_property('imported_object_paths') or [])
    new=set(unreal.EditorAssetLibrary.list_assets(DEST,recursive=True,include_folder=False))-before
    for path in dict.fromkeys(imported+sorted(new)):
        candidate=unreal.EditorAssetLibrary.load_asset(path)
        if isinstance(candidate,expected) and unreal.EditorAssetLibrary.rename_asset(path,DEST+'/'+name):
            return load(name)
    fail(name+' not imported. Inspect Output Log.');return None


def import_texture(name,normal=False,srgb=False):
    obj=load(name)
    if not obj:
        task=unreal.AssetImportTask()
        task.set_editor_property('filename',str(SRC/(name+'.png')))
        task.set_editor_property('destination_path',DEST)
        task.set_editor_property('destination_name',name)
        task.set_editor_property('automated',True)
        task.set_editor_property('save',True)
        task.set_editor_property('replace_existing',False)
        unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
        obj=load(name)
    if not isinstance(obj,unreal.Texture2D): raise RuntimeError('Missing texture '+name)
    obj.set_editor_property('srgb',srgb)
    if normal:
        obj.set_editor_property('compression_settings',unreal.TextureCompressionSettings.TC_NORMALMAP)
        obj.set_editor_property('flip_green_channel',True)
    elif not srgb:
        obj.set_editor_property('compression_settings',unreal.TextureCompressionSettings.TC_MASKS)
    unreal.EditorAssetLibrary.save_loaded_asset(obj)
    return obj

def install_material(rig):
    props=[
      ('BaseColor',unreal.MaterialProperty.MP_BASE_COLOR,unreal.MaterialSamplerType.SAMPLERTYPE_COLOR,'RGB',False,True),
      ('Normal',unreal.MaterialProperty.MP_NORMAL,unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL,'RGB',True,False),
      ('Roughness',unreal.MaterialProperty.MP_ROUGHNESS,unreal.MaterialSamplerType.SAMPLERTYPE_MASKS,'R',False,False),
      ('Metallic',unreal.MaterialProperty.MP_METALLIC,unreal.MaterialSamplerType.SAMPLERTYPE_MASKS,'R',False,False)]
    textures=[import_texture('T_Witch_'+key,normal,srgb) for key,_,_,_,normal,srgb in props]
    material=load('M_D15Witch')
    if not material:
        material=unreal.AssetToolsHelpers.get_asset_tools().create_asset('M_D15Witch',DEST,unreal.Material,unreal.MaterialFactoryNew())
    if not isinstance(material,unreal.Material):raise RuntimeError('Cannot create material')
    editor=unreal.MaterialEditingLibrary
    editor.delete_all_material_expressions(material)
    material.set_editor_property('two_sided',True)
    for i,((key,prop,sampler,output,_,_),tex) in enumerate(zip(props,textures)):
        expr=editor.create_material_expression(material,unreal.MaterialExpressionTextureSample,-500,i*260)
        expr.set_editor_property('texture',tex)
        expr.set_editor_property('sampler_type',sampler)
        if not editor.connect_material_property(expr,output,prop):raise RuntimeError('Cannot connect '+key)
    editor.recompile_material(material)
    unreal.EditorAssetLibrary.save_loaded_asset(material)
    slots=rig.get_editor_property('materials')
    if not slots: raise RuntimeError('No material slots on rig')
    for slot in slots:slot.set_editor_property('material_interface',material)
    rig.set_editor_property('materials',slots)
    unreal.EditorAssetLibrary.save_loaded_asset(rig)
    return True

def run():
    unreal.EditorAssetLibrary.make_directory(DEST)
    rig=import_one('SK_Witch',SRC/FILES['SK_Witch'])
    if not isinstance(rig,unreal.SkeletalMesh):return False
    skeleton=rig.get_editor_property('skeleton')
    if not skeleton:return False
    for name in ('A_WitchIdle','A_WitchWalk','A_WitchRun','A_WitchCast'):
        clip=import_one(name,SRC/FILES[name],skeleton)
        if not isinstance(clip,unreal.AnimSequence) or clip.get_editor_property('skeleton')!=skeleton:
            fail(name+' missing or incompatible; D13 fallback stays available.')
            return False
    try:install_material(rig)
    except Exception as exc:
        fail('PBR material installation failed: '+str(exc));return False
    log('READY: D15 mesh, four compatible clips and PBR textures. Restart Play.')
    return True
if __name__=='__main__':run()
