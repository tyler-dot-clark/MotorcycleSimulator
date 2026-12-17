"""Create the initial non-partitioned UE map once. Never replace an existing asset."""
import unreal

path = "/Game/Maps/PracticeLot"
levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
editor = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
if unreal.EditorAssetLibrary.does_asset_exist(path) or not levels.new_level(path):
    raise RuntimeError("Practice map exists or creation failed")

world = editor.get_editor_world()
world.get_world_settings().set_editor_property("default_game_mode", unreal.PracticeGameMode)
lot = actors.spawn_actor_from_class(unreal.PracticeLot, unreal.Vector(0, 0, 0))
start = actors.spawn_actor_from_class(unreal.PlayerStart, unreal.Vector(-5000, -1200, 96))
if not lot or not start or not levels.save_current_level():
    raise RuntimeError("Failed to populate practice map")
unreal.log("Saved practice map and rider start at " + str(start.get_actor_location()))
