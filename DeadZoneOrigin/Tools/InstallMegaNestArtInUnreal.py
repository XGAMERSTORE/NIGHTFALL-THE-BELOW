"""DEAD ZONE Mega Nest art setup — run from UE5.8 Tools > Execute Python Script.

Installs ORIGINAL .obj organic meshes included with the project and creates a
very faint fresnel-based dome membrane. No web download, paid assets or license
are required. For true AAA models replace these with licensed production meshes
at the same Content Browser paths.
"""
from pathlib import Path
import traceback
import unreal

log=unreal.log
editor=unreal.EditorAssetLibrary
tools=unreal.AssetToolsHelpers.get_asset_tools()
matlib=unreal.MaterialEditingLibrary
root=Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
art=root/'SourceArt'/'MegaNest'

for folder in ['/Game/Production','/Game/Production/MegaNest','/Game/Production/MegaNest/Textures']:
    if not editor.does_directory_exist(folder): editor.make_directory(folder)

def imported(path,where,name):
    assetpath=where+'/'+name
    old=editor.load_asset(assetpath)
    if old: return old
    if not path.is_file():
        log('MISSING SOURCE: '+str(path))
        return None
    t=unreal.AssetImportTask()
    t.filename=str(path)
    t.destination_path=where
    t.destination_name=name
    t.automated=True
    t.replace_existing=True
    t.save=True
    tools.import_asset_tasks([t])
    asset=editor.load_asset(assetpath)
    if asset: return asset
    for objpath in t.imported_object_paths or []:
        obj=editor.load_asset(objpath)
        if obj:
            if objpath!=assetpath:
                try:
                    if editor.rename_asset(objpath,assetpath): return editor.load_asset(assetpath)
                except Exception as exc:
                    unreal.log_warning(str(exc))
            return obj
    unreal.log_warning('Import failure for '+str(path))
    return None

textures={}
for key in ('A','N','R'):
    name='T_Organic_'+key
    textures[key]=imported(art/(name+'.png'),'/Game/Production/MegaNest/Textures',name)

organic=editor.load_asset('/Game/Production/MegaNest/M_OrganicFlesh')
if organic is None:
    organic=tools.create_asset('M_OrganicFlesh','/Game/Production/MegaNest',unreal.Material,unreal.MaterialFactoryNew())
    for key,prop,y in [
        ('A',unreal.MaterialProperty.MP_BASE_COLOR,0),
        ('N',unreal.MaterialProperty.MP_NORMAL,220),
        ('R',unreal.MaterialProperty.MP_ROUGHNESS,440)]:
        tex=textures.get(key)
        if tex is None: continue
        if key in ('N','R'):
            try: tex.set_editor_property('srgb',False)
            except Exception: pass
        if key=='N':
            try: tex.set_editor_property('compression_settings',unreal.TextureCompressionSettings.TC_NORMALMAP)
            except Exception: pass
        ts=matlib.create_material_expression(organic,unreal.MaterialExpressionTextureSample,-460,y)
        ts.set_editor_property('texture',tex)
        if key=='N':
            ts.set_editor_property('sampler_type',unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
            matlib.connect_material_property(ts,'RGB',prop)
        elif key=='R': matlib.connect_material_property(ts,'R',prop)
        else: matlib.connect_material_property(ts,'RGB',prop)
    matlib.recompile_material(organic)
    editor.save_loaded_asset(organic)

count=0
for model in ('OrganicTendril','CavernColumn','CavernWall','CavernCeiling','CavernFloor'):
    name='SM_'+model
    try:
        mesh=imported(art/(name+'.obj'),'/Game/Production/MegaNest',name)
        if isinstance(mesh,unreal.StaticMesh):
            try:
                mesh.set_material(0,organic)
                editor.save_loaded_asset(mesh)
            except Exception as exc:
                unreal.log_warning('Material assign %s: %s'%(name,exc))
            count+=1
            log('OK organic mesh '+name)
    except Exception as exc:
        unreal.log_error('FAILED %s: %s'%(name,exc))
        unreal.log_error(traceback.format_exc())

# The dome must be TRANSLUCENT and two-sided. NEVER substitute opaque default
# BasicShapeMaterial here; the C++ code hides the dome when this is missing.
mempath='/Game/Production/MegaNest/M_AlmostInvisibleMembrane'
membrane=editor.load_asset(mempath)
if not membrane:
    membrane=tools.create_asset('M_AlmostInvisibleMembrane','/Game/Production/MegaNest',unreal.Material,unreal.MaterialFactoryNew())
    try:
        membrane.set_editor_property('blend_mode',unreal.BlendMode.BLEND_TRANSLUCENT)
        membrane.set_editor_property('two_sided',True)
        try:
            membrane.set_editor_property('shading_model',unreal.MaterialShadingModel.MSM_UNLIT)
        except Exception:
            pass
        fres=matlib.create_material_expression(membrane,unreal.MaterialExpressionFresnel,-690,0)
        strength=matlib.create_material_expression(membrane,unreal.MaterialExpressionScalarParameter,-690,220)
        strength.set_editor_property('parameter_name','RimOpacity')
        strength.set_editor_property('default_value',.18)
        mul=matlib.create_material_expression(membrane,unreal.MaterialExpressionMultiply,-460,0)
        matlib.connect_material_expressions(fres,'',mul,'A')
        matlib.connect_material_expressions(strength,'',mul,'B')
        base=matlib.create_material_expression(membrane,unreal.MaterialExpressionScalarParameter,-460,180)
        base.set_editor_property('parameter_name','BaseOpacity')
        base.set_editor_property('default_value',.015)
        add=matlib.create_material_expression(membrane,unreal.MaterialExpressionAdd,-210,0)
        matlib.connect_material_expressions(mul,'',add,'A')
        matlib.connect_material_expressions(base,'',add,'B')
        matlib.connect_material_property(add,'',unreal.MaterialProperty.MP_OPACITY)
        color=matlib.create_material_expression(membrane,unreal.MaterialExpressionVectorParameter,-460,420)
        color.set_editor_property('parameter_name','VeilColor')
        color.set_editor_property('default_value',unreal.LinearColor(.14,.025,.22,1))
        glow=matlib.create_material_expression(membrane,unreal.MaterialExpressionScalarParameter,-210,400)
        glow.set_editor_property('parameter_name','GlowStrength')
        glow.set_editor_property('default_value',.08)
        emissive=matlib.create_material_expression(membrane,unreal.MaterialExpressionMultiply,0,340)
        matlib.connect_material_expressions(color,'',emissive,'A')
        matlib.connect_material_expressions(glow,'',emissive,'B')
        matlib.connect_material_property(emissive,'',unreal.MaterialProperty.MP_EMISSIVE_COLOR)
        matlib.recompile_material(membrane)
        editor.save_loaded_asset(membrane)
        log('OK: translucent, nonblocking dome membrane')
    except Exception as exc:
        unreal.log_error('Membrane material failed: '+str(exc))
        unreal.log_error(traceback.format_exc())

log('DEAD ZONE MEGA NEST: imported %d/5 organic mesh assets.'%count)
log('Restart PIE to instantiate the membrane, arena and newly imported geometry.')
