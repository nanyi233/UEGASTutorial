"""
UE 5.8 Editor Python Asset Generator for Demo01_BasicCombat
Generates:
  - /Game/Input/IA_Move, IA_Look, IA_Jump, IA_BasicAttack, IA_Restart
  - /Game/Input/IMC_Demo01
  - /Game/Blueprints/BP_PlayerCharacter, BP_EnemyCharacter, BP_BasicCombatGameMode
  - /Game/Maps/Map_Demo01 (3D combat arena with floor, walls, lights, PlayerStart, 3 Enemies)
"""

import unreal


def ensure_dir(path):
    if not unreal.EditorAssetLibrary.does_directory_exist(path):
        unreal.EditorAssetLibrary.make_directory(path)


def create_input_action(asset_tools, folder, name, value_type):
    asset_path = f"{folder}/{name}"
    if unreal.EditorAssetLibrary.does_asset_exist(asset_path):
        ia = unreal.EditorAssetLibrary.load_asset(asset_path)
    else:
        factory = unreal.DataAssetFactory()
        factory.set_editor_property("data_asset_class", unreal.InputAction)
        ia = asset_tools.create_asset(name, folder, unreal.InputAction, factory)
    ia.set_editor_property("value_type", value_type)
    unreal.EditorAssetLibrary.save_loaded_asset(ia)
    return ia


def make_key(name):
    k = unreal.Key()
    k.import_text(name)
    return k


def create_input_mapping_context(asset_tools, folder, name, actions):
    asset_path = f"{folder}/{name}"
    if unreal.EditorAssetLibrary.does_asset_exist(asset_path):
        imc = unreal.EditorAssetLibrary.load_asset(asset_path)
        imc.unmap_all()
    else:
        factory = unreal.DataAssetFactory()
        factory.set_editor_property("data_asset_class", unreal.InputMappingContext)
        imc = asset_tools.create_asset(name, folder, unreal.InputMappingContext, factory)

    # WASD
    m_w = imc.map_key(actions["Move"], make_key("W"))
    swizzle_w = unreal.InputModifierSwizzleAxis(outer=imc)
    swizzle_w.set_editor_property("order", unreal.InputAxisSwizzle.YXZ)
    m_w.modifiers = [swizzle_w]

    m_s = imc.map_key(actions["Move"], make_key("S"))
    swizzle_s = unreal.InputModifierSwizzleAxis(outer=imc)
    swizzle_s.set_editor_property("order", unreal.InputAxisSwizzle.YXZ)
    neg_s = unreal.InputModifierNegate(outer=imc)
    m_s.modifiers = [swizzle_s, neg_s]

    imc.map_key(actions["Move"], make_key("D"))

    m_a = imc.map_key(actions["Move"], make_key("A"))
    neg_a = unreal.InputModifierNegate(outer=imc)
    m_a.modifiers = [neg_a]

    # Mouse Look
    m_look = imc.map_key(actions["Look"], make_key("Mouse2D"))
    neg_y = unreal.InputModifierNegate(outer=imc)
    neg_y.set_editor_property("x", False)
    neg_y.set_editor_property("y", True)
    neg_y.set_editor_property("z", False)
    m_look.modifiers = [neg_y]

    imc.map_key(actions["Jump"], make_key("SpaceBar"))
    imc.map_key(actions["Attack"], make_key("LeftMouseButton"))
    imc.map_key(actions["Attack"], make_key("J"))
    imc.map_key(actions["Restart"], make_key("R"))

    unreal.EditorAssetLibrary.save_loaded_asset(imc)
    return imc


def create_blueprint(asset_tools, folder, name, parent_class):
    asset_path = f"{folder}/{name}"
    if unreal.EditorAssetLibrary.does_asset_exist(asset_path):
        return unreal.EditorAssetLibrary.load_asset(asset_path)
    factory = unreal.BlueprintFactory()
    factory.set_editor_property("parent_class", parent_class)
    bp = asset_tools.create_asset(name, folder, unreal.Blueprint, factory)
    unreal.EditorAssetLibrary.save_loaded_asset(bp)
    return bp


def spawn_box(actor_subsys, cube_mesh, mat, label, loc, scale):
    actor = actor_subsys.spawn_actor_from_class(unreal.StaticMeshActor, loc, unreal.Rotator(0, 0, 0))
    actor.set_actor_label(label)
    actor.set_actor_scale3d(scale)
    smc = actor.static_mesh_component
    smc.set_static_mesh(cube_mesh)
    if mat:
        smc.set_material(0, mat)
    return actor


def build_map():
    ensure_dir("/Game/Maps")
    level_subsys = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    actor_subsys = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)

    map_path = "/Game/Maps/Map_Demo01"
    level_subsys.new_level(map_path)

    cube_mesh = unreal.load_asset("/Engine/BasicShapes/Cube.Cube")
    floor_mat = unreal.load_asset("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial")

    # Arena floor (30m x 30m)
    spawn_box(actor_subsys, cube_mesh, floor_mat, "ArenaFloor", unreal.Vector(0, 0, -50), unreal.Vector(30, 30, 1))

    # Arena walls
    spawn_box(actor_subsys, cube_mesh, floor_mat, "Wall_North", unreal.Vector(1500, 0, 120), unreal.Vector(1, 31, 3))
    spawn_box(actor_subsys, cube_mesh, floor_mat, "Wall_South", unreal.Vector(-1500, 0, 120), unreal.Vector(1, 31, 3))
    spawn_box(actor_subsys, cube_mesh, floor_mat, "Wall_East", unreal.Vector(0, 1500, 120), unreal.Vector(31, 1, 3))
    spawn_box(actor_subsys, cube_mesh, floor_mat, "Wall_West", unreal.Vector(0, -1500, 120), unreal.Vector(31, 1, 3))

    # Lighting
    dir_light = actor_subsys.spawn_actor_from_class(
        unreal.DirectionalLight, unreal.Vector(0, 0, 800), unreal.Rotator(-45, -35, 0)
    )
    dir_light.set_actor_label("SunLight")
    sky_light = actor_subsys.spawn_actor_from_class(unreal.SkyLight, unreal.Vector(0, 0, 600), unreal.Rotator(0, 0, 0))
    sky_light.set_actor_label("AmbientSkyLight")
    sky_atmo = actor_subsys.spawn_actor_from_class(unreal.SkyAtmosphere, unreal.Vector(0, 0, 0), unreal.Rotator(0, 0, 0))
    sky_atmo.set_actor_label("SkyAtmosphere")

    # PlayerStart
    ps = actor_subsys.spawn_actor_from_class(unreal.PlayerStart, unreal.Vector(-500, 0, 100), unreal.Rotator(0, 0, 0))
    ps.set_actor_label("PlayerStart_Demo01")

    # Spawn 3 Enemies directly in level
    enemy_cls = unreal.load_class(None, "/Script/Demo01_BasicCombat.BasicCombatEnemyCharacter")
    enemy_locs = [
        unreal.Vector(420, -340, 100),
        unreal.Vector(580, 0, 100),
        unreal.Vector(420, 340, 100),
    ]
    for idx, loc in enumerate(enemy_locs, start=1):
        enemy = actor_subsys.spawn_actor_from_class(enemy_cls, loc, unreal.Rotator(0, 180, 0))
        enemy.set_actor_label(f"Raider_{idx}")

    # Assign GameMode override on WorldSettings
    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    gm_cls = unreal.load_class(None, "/Script/Demo01_BasicCombat.BasicCombatGameMode")
    if world and gm_cls:
        world.get_world_settings().set_editor_property("default_game_mode", gm_cls)

    level_subsys.save_current_level()
    unreal.log("Demo01_BasicCombat: Map_Demo01 generated and saved successfully.")


def main():
    asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
    ensure_dir("/Game/Input")
    ensure_dir("/Game/Blueprints")

    actions = {
        "Move": create_input_action(asset_tools, "/Game/Input", "IA_Move", unreal.InputActionValueType.AXIS2D),
        "Look": create_input_action(asset_tools, "/Game/Input", "IA_Look", unreal.InputActionValueType.AXIS2D),
        "Jump": create_input_action(asset_tools, "/Game/Input", "IA_Jump", unreal.InputActionValueType.BOOLEAN),
        "Attack": create_input_action(asset_tools, "/Game/Input", "IA_BasicAttack", unreal.InputActionValueType.BOOLEAN),
        "Restart": create_input_action(asset_tools, "/Game/Input", "IA_Restart", unreal.InputActionValueType.BOOLEAN),
    }
    create_input_mapping_context(asset_tools, "/Game/Input", "IMC_Demo01", actions)

    player_cls = unreal.load_class(None, "/Script/Demo01_BasicCombat.BasicCombatPlayerCharacter")
    enemy_cls = unreal.load_class(None, "/Script/Demo01_BasicCombat.BasicCombatEnemyCharacter")
    gm_cls = unreal.load_class(None, "/Script/Demo01_BasicCombat.BasicCombatGameMode")

    create_blueprint(asset_tools, "/Game/Blueprints", "BP_PlayerCharacter", player_cls)
    create_blueprint(asset_tools, "/Game/Blueprints", "BP_EnemyCharacter", enemy_cls)
    create_blueprint(asset_tools, "/Game/Blueprints", "BP_BasicCombatGameMode", gm_cls)

    build_map()
    unreal.EditorAssetLibrary.save_directory("/Game", only_if_is_dirty=False, recursive=True)
    unreal.log("Demo01_BasicCombat: All assets generated successfully!")


if __name__ == "__main__":
    main()
