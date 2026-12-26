import os
import unreal
ROOT = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
REQ = [
    os.path.join(ROOT,'SourceArt','T_Grass_A.png'),
    os.path.join(ROOT,'SourceArt','T_Grass_N.png'),
    os.path.join(ROOT,'SourceArt','T_Grass_R.png'),
    os.path.join(ROOT,'SourceArt','T_Flower_A.png'),
    os.path.join(ROOT,'SourceArt','T_Flower_N.png'),
    os.path.join(ROOT,'SourceArt','T_Flower_R.png'),
    os.path.join(ROOT,'SourceArt','T_Soil_A.png'),
    os.path.join(ROOT,'SourceArt','T_Soil_N.png'),
    os.path.join(ROOT,'SourceArt','T_Soil_R.png'),
]
missing=[p for p in REQ if not os.path.isfile(p)]
if missing:
    unreal.log_error('DEAD ZONE environment assets missing: ' + '; '.join(missing))
else:
    unreal.log('DEAD ZONE environment textures found: %d' % len(REQ))
