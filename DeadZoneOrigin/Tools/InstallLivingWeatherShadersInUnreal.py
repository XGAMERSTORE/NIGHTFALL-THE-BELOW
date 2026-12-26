"""DEAD ZONE D2: run inside Unreal Editor 5.8: Tools > Execute Python Script.

Builds runtime-parameterized living foliage (World Position Offset), wet PBR
surfaces, translucent rain streaks and a translucent tornado funnel.
RUN AFTER Tools/ImportArtInUnreal.py (for built-in texture maps) and
InstallRealisticWebAssetsInUnreal.py (for any external environment assets).
This script creates shaders, not licensed film/TV imagery.
"""
import unreal
import traceback

log=unreal.log
editor=unreal.EditorAssetLibrary
factory=unreal.MaterialFactoryNew
assets=unreal.AssetToolsHelpers.get_asset_tools()
ml=unreal.MaterialEditingLibrary
where='/Game/Production/Weather'
if not editor.does_directory_exist(where): editor.make_directory(where)

def mat(name, translucent=False, two_sided=False):
    location=where+'/'+name
    old=editor.load_asset(location)
    if old:
        log('ALREADY EXISTS '+location)
        return old, False
    m=assets.create_asset(name,where,unreal.Material,factory())
    if translucent:
        m.set_editor_property('blend_mode',unreal.BlendMode.BLEND_TRANSLUCENT)
        try: m.set_editor_property('shading_model',unreal.MaterialShadingModel.MSM_UNLIT)
        except Exception: pass
    if two_sided: m.set_editor_property('two_sided',True)
    return m, True

def node(material, cls, x, y):
    return ml.create_material_expression(material,cls,x,y)

def connect(source, output, dest, input_name):
    ml.connect_material_expressions(source,output,dest,input_name)

def constant(material, amount, x, y):
    n=node(material,unreal.MaterialExpressionConstant,x,y)
    n.set_editor_property('r',float(amount))
    return n

def color(material, rgba, x,y):
    n=node(material,unreal.MaterialExpressionConstant3Vector,x,y)
    n.set_editor_property('constant',unreal.LinearColor(*rgba))
    return n

def param(material, name, val, x, y):
    n=node(material,unreal.MaterialExpressionScalarParameter,x,y)
    n.set_editor_property('parameter_name',name)
    n.set_editor_property('default_value',float(val))
    return n

def multiply(material, a, b, x, y, output_a='', output_b=''):
    n=node(material,unreal.MaterialExpressionMultiply,x,y)
    connect(a,output_a,n,'A');connect(b,output_b,n,'B')
    return n

def sample(material, texname, x,y):
    tex=editor.load_asset('/Game/Generated/Textures/T_'+texname)
    if not isinstance(tex,unreal.Texture2D):return None
    expr=node(material,unreal.MaterialExpressionTextureSample,x,y)
    expr.set_editor_property('texture',tex)
    if texname.endswith('_N'):
        expr.set_editor_property('sampler_type',unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    return expr

def save(material):
    ml.recompile_material(material)
    editor.save_loaded_asset(material)
    log('OK shader '+material.get_name())

# Directional vertex bending: Time -> sine -> WindStrength -> horizontal WPO.
# No movement of trunk mesh; only leaf / branch material is animated.
try:
    foliage, fresh=mat('M_DZLivingFoliage',two_sided=True)
    if fresh:
        texture=sample(foliage,'Foliage_A',-1200,-300)
        if texture: ml.connect_material_property(texture,'RGB',unreal.MaterialProperty.MP_BASE_COLOR)
        else: ml.connect_material_property(color(foliage,(.08,.16,.07,1),-1200,-300),'',unreal.MaterialProperty.MP_BASE_COLOR)
        normal=sample(foliage,'Foliage_N',-1200,-90)
        if normal:ml.connect_material_property(normal,'RGB',unreal.MaterialProperty.MP_NORMAL)
        ml.connect_material_property(constant(foliage,.75,-1100,100),'',unreal.MaterialProperty.MP_ROUGHNESS)
        time=node(foliage,unreal.MaterialExpressionTime,-1200,380)
        speed=param(foliage,'WindSpeed',1.6,-1200,550)
        offset=multiply(foliage,time,speed,-950,390)
        wave=node(foliage,unreal.MaterialExpressionSine,-750,390)
        connect(offset,'',wave,'Input')
        strength=param(foliage,'WindStrength',.5,-950,590)
        amount=multiply(foliage,wave,strength,-540,410)
        cm=constant(foliage,22.0,-680,600)
        amplified=multiply(foliage,amount,cm,-310,440)
        direction=color(foliage,(.70,.36,.03,1),-530,660)
        wpo=multiply(foliage,amplified,direction,-70,470)
        ml.connect_material_property(wpo,'',unreal.MaterialProperty.MP_WORLD_POSITION_OFFSET)
        save(foliage)
except Exception as exc:
    unreal.log_error('D2 WPO foliage setup failed: '+str(exc));unreal.log_error(traceback.format_exc())

# Dynamic wetness: retain colour/normal/roughness maps. Rain reduces roughness and darkens albedo.
for stem in ('Ground','Rock','CoastalSand','Road','Concrete'):
    try:
        wet,fresh=mat('M_DZWet'+stem)
        if not fresh:continue
        albedo=sample(wet,stem+'_A',-1200,-350)
        roughness=sample(wet,stem+'_R',-1200,-80)
        normal=sample(wet,stem+'_N',-1200,140)
        if normal: ml.connect_material_property(normal,'RGB',unreal.MaterialProperty.MP_NORMAL)
        amount=param(wet,'Wetness',.0,-1000,490)
        dark=node(wet,unreal.MaterialExpressionLinearInterpolate,-700,-360)
        connect(constant(wet,1.,-1000,-440),'',dark,'A')
        connect(constant(wet,.57,-1000,-290),'',dark,'B')
        connect(amount,'',dark,'Alpha')
        base=albedo if albedo is not None else color(wet,(.16,.19,.16,1),-1200,-350)
        shaded=multiply(wet,base,dark,-430,-330,output_a='RGB' if albedo else '')
        ml.connect_material_property(shaded,'',unreal.MaterialProperty.MP_BASE_COLOR)
        lerp=node(wet,unreal.MaterialExpressionLinearInterpolate,-520,10)
        if roughness:connect(roughness,'R',lerp,'A')
        else:connect(constant(wet,.82,-900,100),'',lerp,'A')
        connect(constant(wet,.1,-900,250),'',lerp,'B')
        connect(amount,'',lerp,'Alpha')
        ml.connect_material_property(lerp,'',unreal.MaterialProperty.MP_ROUGHNESS)
        save(wet)
    except Exception as exc:
        unreal.log_error('D2 wet material '+stem+': '+str(exc));unreal.log_error(traceback.format_exc())

for name, rgb, alpha in (
    ('M_DZRainStreak',(.33,.45,.63,1),.48),
    ('M_DZTornadoMist',(.12,.14,.17,1),.14),
):
    try:
        material,fresh=mat(name,translucent=True,two_sided=True)
        if not fresh:continue
        tint=color(material,rgb,-500,-160)
        ml.connect_material_property(tint,'',unreal.MaterialProperty.MP_EMISSIVE_COLOR)
        vertex=node(material,unreal.MaterialExpressionVertexColor,-500,100)
        opacity=multiply(material,vertex,constant(material,alpha,-510,300),-220,110,output_a='A')
        ml.connect_material_property(opacity,'',unreal.MaterialProperty.MP_OPACITY)
        save(material)
    except Exception as exc:
        unreal.log_error('D2 translucent weather '+name+': '+str(exc));unreal.log_error(traceback.format_exc())

log('D2 shader setup complete. Restart Play in Editor; test wind, rain, and lighting in-game.')
