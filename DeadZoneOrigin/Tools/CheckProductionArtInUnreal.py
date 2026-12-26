"""Checks if REAL production PBR / 3D models were actually imported in UE."""
import unreal
assets={
 'whole tree':'/Game/Production/Environment/SM_IslandTree01',
 'moss rocks':'/Game/Production/Environment/SM_RockMossSet01',
 'abandoned covered car':'/Game/Production/Environment/SM_CoveredCar',
 'rusty barrel':'/Game/Production/Environment/SM_Barrel01',
 'dead tree trunk':'/Game/Production/Environment/SM_DeadTrunk02',
 'grass PBR':'/Game/Production/Materials/M_Prod_Ground',
 'rock PBR':'/Game/Production/Materials/M_Prod_Rock',
 'asphalt PBR':'/Game/Production/Materials/M_Prod_Road',
 'concrete PBR':'/Game/Production/Materials/M_Prod_Concrete',
 'beach PBR':'/Game/Production/Materials/M_Prod_CoastalSand',
 'soil PBR':'/Game/Production/Materials/M_Prod_Soil',
}
ok=[]
for role,path in assets.items():
 if unreal.EditorAssetLibrary.does_asset_exist(path):
  ok.append(role)
  unreal.log('DEAD ZONE PRODUCTION | OK %s: %s'%(role,path))
 else:
  unreal.log_warning('DEAD ZONE PRODUCTION | MISSING %s: %s'%(role,path))
unreal.log('DEAD ZONE PRODUCTION | installed %d of %d'% (len(ok),len(assets)))
