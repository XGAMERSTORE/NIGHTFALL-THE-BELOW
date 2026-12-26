"""Run inside UE5.8 editor Python console: exec(open(r'C:/.../HorrorGame/Tools/ImportArtInUnreal.py',encoding='utf-8').read())"""
import os
import unreal

ROOT = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
ART = os.path.join(ROOT, 'SourceArt')
TYPES = ['Ground','Road','Concrete','Metal','Bark','Foliage','Rock','Infection','Bone']
TOOLS = unreal.AssetToolsHelpers.get_asset_tools()
EDITOR = unreal.EditorAssetLibrary
MATLIB = unreal.MaterialEditingLibrary


def ensure_folder(path):
    if not EDITOR.does_directory_exist(path):
        EDITOR.make_directory(path)


for folder in ('/Game/Generated/Textures', '/Game/Generated/Materials', '/Game/Generated/Audio'):
    ensure_folder(folder)

jobs=[]
for name in TYPES:
    for suffix in ('A','N','R'):
        file=os.path.join(ART,'T_%s_%s.png' % (name,suffix))
        job=unreal.AssetImportTask()
        job.filename=file
        job.destination_path='/Game/Generated/Textures'
        job.automated=True
        job.replace_existing=True
        job.save=True
        jobs.append(job)
audio=unreal.AssetImportTask()
audio.filename=os.path.join(ART,'AmbientWind.wav')
audio.destination_path='/Game/Generated/Audio'
audio.automated=True
audio.replace_existing=True
audio.save=True
jobs.append(audio)
TOOLS.import_asset_tasks(jobs)


def new_material(name):
    path='/Game/Generated/Materials/'+name
    old=EDITOR.load_asset(path)
    if old:
        return old, False
    return TOOLS.create_asset(name,'/Game/Generated/Materials',unreal.Material,unreal.MaterialFactoryNew()), True


master, made=new_material('M_Tint')
if made:
    color=MATLIB.create_material_expression(master,unreal.MaterialExpressionVectorParameter,-450,0)
    color.set_editor_property('parameter_name','Color')
    color.set_editor_property('default_value',unreal.LinearColor(.2,.3,.2,1))
    MATLIB.connect_material_property(color,'',unreal.MaterialProperty.MP_BASE_COLOR)
    rough=MATLIB.create_material_expression(master,unreal.MaterialExpressionScalarParameter,-450,200)
    rough.set_editor_property('parameter_name','Roughness')
    rough.set_editor_property('default_value',.89)
    MATLIB.connect_material_property(rough,'',unreal.MaterialProperty.MP_ROUGHNESS)
    MATLIB.recompile_material(master)
    EDITOR.save_loaded_asset(master)

for name in TYPES:
    mat, made=new_material('M_'+name)
    if not made:
        unreal.log('Material exists (reusing): M_'+name)
        continue
    for suffix,prop,srgb in (
        ('A',unreal.MaterialProperty.MP_BASE_COLOR,True),
        ('N',unreal.MaterialProperty.MP_NORMAL,False),
        ('R',unreal.MaterialProperty.MP_ROUGHNESS,False),
    ):
        tx=EDITOR.load_asset('/Game/Generated/Textures/T_%s_%s'%(name,suffix))
        if not tx:
            unreal.log_warning('Missing texture %s_%s'%(name,suffix))
            continue
        tx.set_editor_property('srgb',srgb)
        sample=MATLIB.create_material_expression(mat,unreal.MaterialExpressionTextureSample,-450,{'A':0,'N':200,'R':400}[suffix])
        sample.set_editor_property('texture',tx)
        if suffix=='N':
            sample.set_editor_property('sampler_type',unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
        MATLIB.connect_material_property(sample,'RGB' if suffix!='R' else 'R',prop)
        EDITOR.save_loaded_asset(tx)
    MATLIB.recompile_material(mat)
    EDITOR.save_loaded_asset(mat)
    unreal.log('Created material M_'+name)

sound=EDITOR.load_asset('/Game/Generated/Audio/AmbientWind')
if sound:
    try:
        sound.set_editor_property('looping',True)
        EDITOR.save_loaded_asset(sound)
    except Exception:
        unreal.log_warning('Set AmbientWind to Loop in asset details for continuous audio.')
unreal.log('DEAD ZONE art import complete. Stop and restart PIE to see materials.')

# Create a saved persistent level for Windows packaging. The geometry is still built at runtime.
try:
    map_asset='/Game/Maps/L_DeadZone'
    ensure_folder('/Game/Maps')
    levels=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    if not EDITOR.does_asset_exist(map_asset):
        if levels.new_level(map_asset,True):
            unreal.log('Created partitioned level scaffold: '+map_asset)
        else:
            unreal.log_warning('Could not create level; game still runs on Engine/Maps/Entry.')
    else:
        levels.load_level(map_asset)
    if EDITOR.does_asset_exist(map_asset):
        import_path=os.path.join(ROOT,'Config','DefaultEngine.ini')
        with open(import_path,'r',encoding='utf-8') as fh:
            cfg=fh.read()
        cfg=cfg.replace('GameDefaultMap=/Engine/Maps/Entry','GameDefaultMap='+map_asset)
        cfg=cfg.replace('EditorStartupMap=/Engine/Maps/Entry','EditorStartupMap='+map_asset)
        with open(import_path,'w',encoding='utf-8') as fh:
            fh.write(cfg)
        unreal.log('Set project default map to '+map_asset+' (restart Unreal Editor).')
except Exception as exc:
    unreal.log_warning('Could not create packaged map automatically: '+str(exc))

# Import original detailed characters with the same one-click operation.
try:
    char_script=os.path.join(ROOT,'Tools','ImportCharactersInUnreal.py')
    if os.path.isfile(char_script):
        with open(char_script,'r',encoding='utf-8') as fh:
            exec(compile(fh.read(),char_script,'exec'),{'__name__':'__dz_character_import__'})
except Exception as exc:
    unreal.log_error('DEAD ZONE character import failed. Retry Tools/ImportCharactersInUnreal.py: '+str(exc))

# Vehicle / base defense GLB meshes
try:
    vehicle_script=os.path.join(ROOT,'Tools','ImportVehiclesInUnreal.py')
    if os.path.isfile(vehicle_script):
        with open(vehicle_script,'r',encoding='utf-8') as fh:
            exec(compile(fh.read(),vehicle_script,'exec'),{'__name__':'__dz_vehicle_import__'})
except Exception as exc:
    unreal.log_error('DEAD ZONE vehicle import failed. Retry Tools/ImportVehiclesInUnreal.py: '+str(exc))

# Magic combat companion and emissive spell material.
try:
    sabrina_script=os.path.join(ROOT,'Tools','ImportSabrinaInUnreal.py')
    if os.path.isfile(sabrina_script):
        with open(sabrina_script,'r',encoding='utf-8') as file:
            exec(compile(file.read(),sabrina_script,'exec'),{'__name__':'__dz_sabrina_import__'})
except Exception as exc:
    unreal.log_error('Sabrina assets import failed. Retry Tools/ImportSabrinaInUnreal.py: '+str(exc))


# Ground cover, rocks, flowers and environmental dressing.
try:
    env_script=os.path.join(ROOT,'Tools','ImportEnvironmentInUnreal.py')
    if os.path.isfile(env_script):
        with open(env_script,'r',encoding='utf-8') as file:
            exec(compile(file.read(),env_script,'exec'),{'__name__':'__dz_environment_import__'})
except Exception as exc:
    unreal.log_error('Environment assets import failed. Retry Tools/ImportEnvironmentInUnreal.py: '+str(exc))


# River water and opening glass-window materials (optional PBR/translucency).
try:
    river_script=os.path.join(ROOT,'Tools','ImportRiverMaterialsInUnreal.py')
    if os.path.isfile(river_script):
        with open(river_script,'r',encoding='utf-8') as fh:
            exec(compile(fh.read(),river_script,'exec'),{'__name__':'__dz_water_import__'})
except Exception as exc:
    unreal.log_warning('Water material import failed; C++ rivers use fallback material: '+str(exc))


# Optional full 3D ocean and sandy coasts (gameplay C++ meshes do not depend on importer).
try:
    ocean_script=os.path.join(ROOT,'Tools','ImportOceanMaterialsInUnreal.py')
    if os.path.isfile(ocean_script):
        with open(ocean_script,'r',encoding='utf-8') as fh:
            exec(compile(fh.read(),ocean_script,'exec'),{'__name__':'__dz_ocean_import__'})
except Exception as exc:
    unreal.log_warning('Ocean materials import failed; C++ sea still uses a fallback material: '+str(exc))
