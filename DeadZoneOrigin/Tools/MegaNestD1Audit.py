#!/usr/bin/env python3
"""Static source-structure and deterministic progress-key audit for DEAD ZONE D1.

Works without Unreal Engine. Does NOT claim to compile Unreal C++ or test PIE.
"""
from pathlib import Path
import sys

PROJECT = Path(__file__).resolve().parents[1]
SOURCE = PROJECT / 'Source' / 'HorrorGame'

def read(filename: str) -> str:
    return (SOURCE / filename).read_text(encoding='utf-8')

def assert_has(filename: str, *fragments: str) -> None:
    body = read(filename)
    for fragment in fragments:
        assert fragment in body, f'{filename}: expected {fragment!r}'

def stable_key(nest_id: int, inner: bool, index: int) -> int:
    assert 0 <= index < 16
    return nest_id * 32 + (16 if inner else 0) + index

def main() -> None:
    keys = [stable_key(nest_id, inner, idx)
            for nest_id in range(36)
            for inner, count in ((False, 4), (True, 3))
            for idx in range(count)]
    assert len(keys) == len(set(keys)) == 252
    # Simulated saved partial progress: destroyed growths remain absent on restore.
    previous_outer = [stable_key(9, False, 0), stable_key(9, False, 2)]
    previous_inner = [stable_key(9, True, 1)]
    saved = set(previous_outer + previous_inner)
    next_outer = [i for i in range(4) if stable_key(9, False, i) not in saved]
    next_inner = [i for i in range(3) if stable_key(9, True, i) not in saved]
    assert next_outer == [1, 3] and next_inner == [0, 2]
    assert_has('DeadZoneSaveGame.h', 'DestroyedMegaGrowthIds')
    assert_has('DZNestWeakPoint.h', 'FOnNestGrowthDestroyed', 'GrowthIndex')
    assert_has('DZNestWeakPoint.cpp', 'OnGrowthDestroyed.Broadcast(this, GrowthIndex);')
    assert_has('DZMegaNestZone.cpp', 'DestroyedMegaGrowthIds.Contains(SaveKey)',
               'DestroyedMegaGrowthIds.AddUnique(SaveKey)',
               'SaveGameToSlot(Saved,TEXT("DeadZoneAutosave"),0)',
               'Growth->OnGrowthDestroyed.AddDynamic(this,&ADZMegaNestZone::HandleGrowthDestroyed)',
               'GetObjectiveWorldLocation')
    assert_has('HorrorSpawner.cpp', 'TerrainDirector->TerrainHeightAt(X,Y)',
               'EDZMegaNestPhase::InnerGrowths', 'EDZMegaNestPhase::ExposedCore',
               'PhaseInterval=FMath::Min(SpawnInterval,1.2f)')
    assert_has('HorrorHUD.cpp', 'MegaZone->GetObjectiveWorldLocation(From)')
    assert_has('HorrorGameMode.cpp', 'Save->DestroyedNestIds.AddUnique(Spawner->NestId)')
    for filename in ('DZNestWeakPoint.cpp', 'DZMegaNestZone.cpp', 'HorrorSpawner.cpp', 'HorrorHUD.cpp'):
        data=read(filename)
        # Simple syntax sanity that is resistant to comments and strings is intentionally
        # limited; Unreal Engine + UHT remains the authoritative compiler.
        assert data.count('{') == data.count('}'), f'brace mismatch in {filename}'
    print('PASS: 252 unique weak-point keys, restore simulation, 9 source contracts, brace counts')
    print('NOT TESTED: Unreal Engine compilation, physics/collision, runtime PIE, performance')

if __name__ == '__main__':
    try:
        main()
    except AssertionError as exc:
        print('FAIL:', exc, file=sys.stderr)
        raise SystemExit(1)
