"""Execute in Unreal Editor 5.8 AFTER ImportArtInUnreal.py.
Creates M_RiverWater (animated PBR-ish translucent surface) and M_WindowGlass.
If optional shader nodes fail, still creates a basic material; never downloads assets.
"""
import os, unreal
ROOT=unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
ART=os.path.join(ROOT,'SourceArt','T_RiverWater_N.png')
ED=unreal.EditorAssetLibrary
TL=unreal.AssetToolsHelpers.get_asset_tools()
ML=unreal.MaterialEditingLibrary

def folder(path):
    if not ED.does_directory_exist(path): ED.make_directory(path)

folder('/Game/Generated/Textures')
folder('/Game/Generated/Materials')
if os.path.isfile(ART):
    j=unreal.AssetImportTask()
    j.filename=ART
    j.destination_path='/Game/Generated/Textures'
    j.automated=True
    j.replace_existing=True
    j.save=True
    TL.import_asset_tasks([j])

def param(mat,name,value,x,y):
    expr=ML.create_material_expression(mat,unreal.MaterialExpressionScalarParameter,x,y)
    expr.set_editor_property('parameter_name',name)
    expr.set_editor_property('default_value',float(value))
    return expr

def vector(mat,name,r,g,b,x,y):
    expr=ML.create_material_expression(mat,unreal.MaterialExpressionVectorParameter,x,y)
    expr.set_editor_property('parameter_name',name)
    expr.set_editor_property('default_value',unreal.LinearColor(r,g,b,1))
    return expr

def create_material(name,rgb,opacity,roughness,metallic):
    asset='/Game/Generated/Materials/'+name
    if ED.does_asset_exist(asset):
        unreal.log('Material already exists: '+name)
        return ED.load_asset(asset), False
    m=TL.create_asset(name,'/Game/Generated/Materials',unreal.Material,unreal.MaterialFactoryNew())
    if not m: raise RuntimeError('Could not create '+name)
    m.set_editor_property('blend_mode',unreal.BlendMode.BLEND_TRANSLUCENT)
    m.set_editor_property('two_sided',True)
    c=vector(m,'Tint',rgb[0],rgb[1],rgb[2],-600,0)
    ML.connect_material_property(c,'',unreal.MaterialProperty.MP_BASE_COLOR)
    o=param(m,'Opacity',opacity,-600,140)
    ML.connect_material_property(o,'',unreal.MaterialProperty.MP_OPACITY)
    r=param(m,'SurfaceRoughness',roughness,-600,260)
    ML.connect_material_property(r,'',unreal.MaterialProperty.MP_ROUGHNESS)
    # Avoid a metallic term on translucent material if not supported by engine.
    try:
        p=param(m,'SpecularStrength',.62,-600,370)
        ML.connect_material_property(p,'',unreal.MaterialProperty.MP_SPECULAR)
    except Exception as e:
        unreal.log_warning('Specular unavailable: '+str(e))
    ML.recompile_material(m)
    ED.save_loaded_asset(m)
    return m,True

water,fresh=create_material('M_RiverWater',(.025,.14,.17),.78,.11,0.0)
if fresh:
    tx=ED.load_asset('/Game/Generated/Textures/T_RiverWater_N')
    if tx:
        try:
            tx.set_editor_property('srgb',False)
            tx.set_editor_property('compression_settings',unreal.TextureCompressionSettings.TC_NORMALMAP)
            sampler=ML.create_material_expression(water,unreal.MaterialExpressionTextureSample,-220,-250)
            sampler.set_editor_property('texture',tx)
            sampler.set_editor_property('sampler_type',unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
            pan=ML.create_material_expression(water,unreal.MaterialExpressionPanner,-480,-250)
            pan.set_editor_property('speed_x',.015)
            pan.set_editor_property('speed_y',-.048)
            ML.connect_material_expressions(pan,'',sampler,'UVs')
            ML.connect_material_property(sampler,'RGB',unreal.MaterialProperty.MP_NORMAL)
            ML.recompile_material(water)
            ED.save_loaded_asset(water)
        except Exception as exc:
            unreal.log_warning('Animated river normal not configured; base water is usable: '+str(exc))

window,_=create_material('M_WindowGlass',(.045,.11,.14),.46,.06,0.0)
unreal.log('DEAD ZONE river and window materials imported: M_RiverWater + M_WindowGlass')
