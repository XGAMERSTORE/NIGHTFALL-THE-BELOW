"""Run in Unreal Editor on the map which hosts the runtime WorldDirector.

Creates two navigation bounds volumes; requires the Navigation System plugin.
The game's procedural terrain appears at runtime, so actual navigation requires
Runtime Generation = Dynamic for RecastNavMesh. Script never touches cooked assets.
"""
import unreal

TOWNS = {
    "Greendale": (-155000.0, 290000.0),
    "Riverdale": (305000.0, 210000.0),
}

# Unreal's default brush box for a new NavMeshBoundsVolume is approximately
# 200 cm across, so this scale covers most of the playable town streets.
VOLUME_SCALE = unreal.Vector(500.0, 500.0, 70.0)

def run():
    world = unreal.EditorLevelLibrary.get_editor_world()
    if world is None:
        raise RuntimeError("Open the playable game level first.")

    actors = unreal.EditorLevelLibrary.get_all_level_actors()
    existing = {actor.get_actor_label(): actor for actor in actors if isinstance(actor, unreal.NavMeshBoundsVolume)}

    for name, (x, y) in TOWNS.items():
        label = "D5_NavMesh_" + name
        actor = existing.get(label)
        if actor is None:
            actor = unreal.EditorLevelLibrary.spawn_actor_from_class(
                unreal.NavMeshBoundsVolume, unreal.Vector(x, y, 400.0), unreal.Rotator(0, 0, 0)
            )
            if actor is None:
                raise RuntimeError("Failed to spawn " + label)
            actor.set_actor_label(label)
        actor.set_actor_location(unreal.Vector(x, y, 400.0), False, False)
        actor.set_actor_scale3d(VOLUME_SCALE)
        unreal.log("D5: NavMeshBoundsVolume ready: " + label)

    unreal.log_warning("D5: Ensure RecastNavMesh Runtime Generation = Dynamic, then press P to check green walkable areas. Some very distant buildings may remain outside the nav volumes.")
    unreal.EditorLevelLibrary.save_current_level()

if __name__ == '__main__':
    run()
