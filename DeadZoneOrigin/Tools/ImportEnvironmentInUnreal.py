"""Run inside UE5.8 editor after base art import.
Creates environment materials and scatters simple decorative actors.
"""
import os, math, random, unreal
ROOT = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
ART = os.path.join(ROOT, 'SourceArt')
TOOLS = unreal.AssetToolsHelpers.get_asset_tools()
EDITOR = unreal.EditorAssetLibrary
MATLIB = unreal.MaterialEditingLibrary
LEVEL = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
ENV_TYPES = ['Grass','Flower','Soil']
RNG = random.Random(1337)

def ensure_folder(path):
    if not EDITOR.does_directory_exist(path):
        EDITOR.make_directory(path)

for folder in ('/Game/Generated/Textures', '/Game/Generated/Materials', '/Game/Generated/Environment'):
    ensure_folder(folder)

jobs=[]
for name in ENV_TYPES:
    for suffix in ('A','N','R'):
        file=os.path.join(ART, 'T_%s_%s.png' % (name, suffix))
        if os.path.isfile(file):
            job=unreal.AssetImportTask()
            job.filename=file
            job.destination_path='/Game/Generated/Textures'
            job.automated=True
            job.replace_existing=True
            job.save=True
            jobs.append(job)
if jobs:
    TOOLS.import_asset_tasks(jobs)

# create materials
for name in ENV_TYPES:
    path='/Game/Generated/Materials/M_' + name
    mat=EDITOR.load_asset(path)
    newly_created = mat is None
    if newly_created:
        mat=TOOLS.create_asset('M_'+name, '/Game/Generated/Materials', unreal.Material, unreal.MaterialFactoryNew())
    if mat is None:
        unreal.log_warning('Could not create material M_' + name)
        continue
    # Only build graph for a newly created asset; on subsequent runs reuse it.
    if newly_created:
        y_map={'A':0,'N':220,'R':440}
        for suffix, prop, srgb in [('A',unreal.MaterialProperty.MP_BASE_COLOR,True),('N',unreal.MaterialProperty.MP_NORMAL,False),('R',unreal.MaterialProperty.MP_ROUGHNESS,False)]:
            tx=EDITOR.load_asset('/Game/Generated/Textures/T_%s_%s'%(name,suffix))
            if tx:
                try: tx.set_editor_property('srgb', srgb)
                except Exception: pass
                sample=MATLIB.create_material_expression(mat, unreal.MaterialExpressionTextureSample, -450, y_map[suffix])
                sample.set_editor_property('texture', tx)
                if suffix=='N':
                    sample.set_editor_property('sampler_type', unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
                    MATLIB.connect_material_property(sample,'RGB',prop)
                elif suffix=='R':
                    MATLIB.connect_material_property(sample,'R',prop)
                else:
                    MATLIB.connect_material_property(sample,'RGB',prop)
        # mild normal intensity for better surface response
        MATLIB.recompile_material(mat)
        EDITOR.save_loaded_asset(mat)


# The old editor-only scatter created fake cones, spherical boulders and crossed planes
# disconnected from procedural terrain. Removed on purpose. Runtime C++ now
# places true CC0 environment props imported by InstallRealisticWebAssetsInUnreal.py.
unreal.log('DEAD ZONE base environment import done. For real meshes run Tools/InstallRealisticWebAssetsInUnreal.py.')
