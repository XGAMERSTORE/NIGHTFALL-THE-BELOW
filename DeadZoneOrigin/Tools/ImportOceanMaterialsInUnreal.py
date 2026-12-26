"""Optional UE5.8 editor importer: custom coast sand & animated ocean material.
Run AFTER Tools/ImportArtInUnreal.py or allow that script to invoke this.
No third-party assets or Fab downloads required.
"""
import os, unreal
ROOT=unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
ART=os.path.join(ROOT,'SourceArt')
ED=unreal.EditorAssetLibrary
TOOLS=unreal.AssetToolsHelpers.get_asset_tools()
ML=unreal.MaterialEditingLibrary
for dest in ('/Game/Generated/Textures','/Game/Generated/Materials'):
    if not ED.does_directory_exist(dest): ED.make_directory(dest)
files=['T_CoastalSand_A.png','T_CoastalSand_N.png','T_CoastalSand_R.png','T_OceanWater_N.png']
jobs=[]
for name in files:
    path=os.path.join(ART,name)
    if not os.path.isfile(path):
        unreal.log_warning('Missing '+path); continue
    task=unreal.AssetImportTask()
    task.filename=path
    task.destination_path='/Game/Generated/Textures'
    task.automated=True
    task.replace_existing=True
    task.save=True
    jobs.append(task)
if jobs: TOOLS.import_asset_tasks(jobs)

def get_or_create(name):
    target='/Game/Generated/Materials/'+name
    m=ED.load_asset(target)
    if m: return m,False
    m=TOOLS.create_asset(name,'/Game/Generated/Materials',unreal.Material,unreal.MaterialFactoryNew())
    if not m: raise RuntimeError('Material creation failed: '+name)
    return m,True

def connect_texture(mat,asset,suffix,pos,property_):
    tex=ED.load_asset('/Game/Generated/Textures/'+asset)
    if not tex:
        unreal.log_warning('Texture unavailable: '+asset); return None
    tex.set_editor_property('srgb',suffix=='A')
    if suffix=='N':
        tex.set_editor_property('compression_settings',unreal.TextureCompressionSettings.TC_NORMALMAP)
    ED.save_loaded_asset(tex)
    sample=ML.create_material_expression(mat,unreal.MaterialExpressionTextureSample,-380,pos)
    sample.set_editor_property('texture',tex)
    if suffix=='N': sample.set_editor_property('sampler_type',unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    ML.connect_material_property(sample,'R' if suffix=='R' else 'RGB',property_)
    return sample

sand,fresh=get_or_create('M_CoastalSand')
if fresh:
    connect_texture(sand,'T_CoastalSand_A','A',0,unreal.MaterialProperty.MP_BASE_COLOR)
    connect_texture(sand,'T_CoastalSand_N','N',220,unreal.MaterialProperty.MP_NORMAL)
    connect_texture(sand,'T_CoastalSand_R','R',440,unreal.MaterialProperty.MP_ROUGHNESS)
    ML.recompile_material(sand); ED.save_loaded_asset(sand)

ocean,fresh=get_or_create('M_OceanWater')
if fresh:
    # Opaque by design to avoid expensive overdraw across this large prototype map.
    ocean.set_editor_property('two_sided',True)
    color=ML.create_material_expression(ocean,unreal.MaterialExpressionVectorParameter,-600,20)
    color.set_editor_property('parameter_name','DeepOceanTint')
    color.set_editor_property('default_value',unreal.LinearColor(.018,.125,.17,1))
    ML.connect_material_property(color,'',unreal.MaterialProperty.MP_BASE_COLOR)
    rough=ML.create_material_expression(ocean,unreal.MaterialExpressionScalarParameter,-600,210)
    rough.set_editor_property('parameter_name','OceanRoughness')
    rough.set_editor_property('default_value',.12)
    ML.connect_material_property(rough,'',unreal.MaterialProperty.MP_ROUGHNESS)
    try:
        sample=connect_texture(ocean,'T_OceanWater_N','N',350,unreal.MaterialProperty.MP_NORMAL)
        if sample:
            pan=ML.create_material_expression(ocean,unreal.MaterialExpressionPanner,-590,410)
            pan.set_editor_property('speed_x',.012)
            pan.set_editor_property('speed_y',-.018)
            ML.connect_material_expressions(pan,'',sample,'UVs')
    except Exception as exc:
        unreal.log_warning('Ocean panning normal optional: '+str(exc))
    ML.recompile_material(ocean); ED.save_loaded_asset(ocean)
unreal.log('DEAD ZONE coast installed: M_CoastalSand and M_OceanWater')
