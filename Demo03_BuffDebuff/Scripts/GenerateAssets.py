"""UE 5.8 Editor Python Asset Generator for Demo03_BuffDebuff"""

import unreal


def ensure_dir(path):
    if not unreal.EditorAssetLibrary.does_directory_exist(path):
        unreal.EditorAssetLibrary.make_directory(path)


def make_key(name):
    k = unreal.Key()
    k.import_text(name)
    return k


def create_ia(asset_tools, folder, name, value_type):
    path = f"{folder}/{name}"
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        ia = unreal.EditorAssetLibrary.load_asset(path)
    else:
        factory = unreal.DataAssetFactory()
        factory.set_editor_property("data_asset_class", unreal.InputAction)
        ia = asset_tools.create_asset(name, folder, unreal.InputAction, factory)
    ia.set_editor_property("value_type", value_type)
    unreal.EditorAssetLibrary.save_loaded_asset(ia)
    return ia


def create_imc(asset_tools, folder, name, actions):
    path = f"{folder}/{name}"
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        imc = unreal.EditorAssetLibrary.load_asset(path)
        imc.unmap_all()
    else:
        factory = unreal.DataAssetFactory()
        factory.set_editor_property("data_asset_class", unreal.InputMappingContext)
        imc = asset_tools.create_asset(name, folder, unreal.InputMappingContext, factory)

    mw = imc.map_key(actions["Move"], make_key("W"))
    sw = unreal.InputModifierSwizzleAxis(outer=imc)
    sw.set_editor_property("order", unreal.InputAxisSwizzle.YXZ)
    mw.modifiers = [sw]

    ms = imc.map_key(actions["Move"], make_key("S"))
    ss = unreal.InputModifierSwizzleAxis(outer=imc)
    ss.set_editor_property("order", unreal.InputAxisSwizzle.YXZ)
    ms.modifiers = [ss, unreal.InputModifierNegate(outer=imc)]

    imc.map_key(actions["Move"], make_key("D"))
    imc.map_key(actions["Move"], make_key("A")).modifiers = [unreal.InputModifierNegate(outer=imc)]

    ml = imc.map_key(actions["Look"], make_key("Mouse2D"))
    ny = unreal.InputModifierNegate(outer=imc)
    ny.set_editor_property("x", False)
    ny.set_editor_property("y", True)
    ny.set_editor_property("z", False)
    ml.modifiers = [ny]

    imc.map_key(actions["Jump"], make_key("SpaceBar"))
    imc.map_key(actions["PoisonStrike"], make_key("LeftMouseButton"))
    imc.map_key(actions["PoisonStrike"], make_key("One"))
    imc.map_key(actions["FrostSlow"], make_key("RightMouseButton"))
    imc.map_key(actions["FrostSlow"], make_key("Two"))
    imc.map_key(actions["ArcaneShield"], make_key("Q"))
    imc.map_key(actions["ArcaneShield"], make_key("Three"))
    imc.map_key(actions["CleanseWard"], make_key("E"))
    imc.map_key(actions["CleanseWard"], make_key("Four"))
    imc.map_key(actions["Restart"], make_key("R"))

    unreal.EditorAssetLibrary.save_loaded_asset(imc)
    return imc


def create_bp(asset_tools, folder, name, parent_cls):
    path = f"{folder}/{name}"
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        return unreal.EditorAssetLibrary.load_asset(path)
    factory = unreal.BlueprintFactory()
    factory.set_editor_property("parent_class", parent_cls)
    bp = asset_tools.create_asset(name, folder, unreal.Blueprint, factory)
    unreal.EditorAssetLibrary.save_loaded_asset(bp)
    return bp


def spawn_box(actor_subsys, cube, mat, label, loc, scale):
    a = actor_subsys.spawn_actor_from_class(unreal.StaticMeshActor, loc, unreal.Rotator(0, 0, 0))
    a.set_actor_label(label)
    a.set_actor_scale3d(scale)
    a.static_mesh_component.set_static_mesh(cube)
    if mat:
        a.static_mesh_component.set_material(0, mat)


def main():
    asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
    ensure_dir("/Game/Input")
    ensure_dir("/Game/Blueprints")
    ensure_dir("/Game/Maps")

    actions = {
        "Move": create_ia(asset_tools, "/Game/Input", "IA_Move", unreal.InputActionValueType.AXIS2D),
        "Look": create_ia(asset_tools, "/Game/Input", "IA_Look", unreal.InputActionValueType.AXIS2D),
        "Jump": create_ia(asset_tools, "/Game/Input", "IA_Jump", unreal.InputActionValueType.BOOLEAN),
        "PoisonStrike": create_ia(asset_tools, "/Game/Input", "IA_PoisonStrike", unreal.InputActionValueType.BOOLEAN),
        "FrostSlow": create_ia(asset_tools, "/Game/Input", "IA_FrostSlow", unreal.InputActionValueType.BOOLEAN),
        "ArcaneShield": create_ia(asset_tools, "/Game/Input", "IA_ArcaneShield", unreal.InputActionValueType.BOOLEAN),
        "CleanseWard": create_ia(asset_tools, "/Game/Input", "IA_CleanseWard", unreal.InputActionValueType.BOOLEAN),
        "Restart": create_ia(asset_tools, "/Game/Input", "IA_Restart", unreal.InputActionValueType.BOOLEAN),
    }
    create_imc(asset_tools, "/Game/Input", "IMC_Demo03", actions)

    create_bp(asset_tools, "/Game/Blueprints", "BP_PlayerCharacter", unreal.load_class(None, "/Script/Demo03_BuffDebuff.BuffDebuffPlayerCharacter"))
    create_bp(asset_tools, "/Game/Blueprints", "BP_EnemyCharacter", unreal.load_class(None, "/Script/Demo03_BuffDebuff.BuffDebuffEnemyCharacter"))
    create_bp(asset_tools, "/Game/Blueprints", "BP_BuffDebuffGameMode", unreal.load_class(None, "/Script/Demo03_BuffDebuff.BuffDebuffGameMode"))

    level_subsys = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    actor_subsys = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    level_subsys.new_level("/Game/Maps/Map_Demo03")

    cube = unreal.load_asset("/Engine/BasicShapes/Cube.Cube")
    mat = unreal.load_asset("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial")
    spawn_box(actor_subsys, cube, mat, "ArenaFloor", unreal.Vector(0, 0, -50), unreal.Vector(34, 34, 1))
    spawn_box(actor_subsys, cube, mat, "Wall_N", unreal.Vector(1700, 0, 120), unreal.Vector(1, 35, 3))
    spawn_box(actor_subsys, cube, mat, "Wall_S", unreal.Vector(-1700, 0, 120), unreal.Vector(1, 35, 3))
    spawn_box(actor_subsys, cube, mat, "Wall_E", unreal.Vector(0, 1700, 120), unreal.Vector(35, 1, 3))
    spawn_box(actor_subsys, cube, mat, "Wall_W", unreal.Vector(0, -1700, 120), unreal.Vector(35, 1, 3))

    actor_subsys.spawn_actor_from_class(unreal.DirectionalLight, unreal.Vector(0, 0, 800), unreal.Rotator(-45, -35, 0))
    actor_subsys.spawn_actor_from_class(unreal.SkyLight, unreal.Vector(0, 0, 600), unreal.Rotator(0, 0, 0))
    actor_subsys.spawn_actor_from_class(unreal.SkyAtmosphere, unreal.Vector(0, 0, 0), unreal.Rotator(0, 0, 0))
    actor_subsys.spawn_actor_from_class(unreal.PlayerStart, unreal.Vector(-550, 0, 100), unreal.Rotator(0, 0, 0))

    enemy_cls = unreal.load_class(None, "/Script/Demo03_BuffDebuff.BuffDebuffEnemyCharacter")
    for idx, loc in enumerate([unreal.Vector(500, -340, 100), unreal.Vector(660, 0, 100), unreal.Vector(500, 340, 100)], start=1):
        e = actor_subsys.spawn_actor_from_class(enemy_cls, loc, unreal.Rotator(0, 180, 0))
        e.set_actor_label(f"VenomWarden_{idx}")

    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    gm_cls = unreal.load_class(None, "/Script/Demo03_BuffDebuff.BuffDebuffGameMode")
    if world and gm_cls:
        world.get_world_settings().set_editor_property("default_game_mode", gm_cls)

    level_subsys.save_current_level()
    unreal.EditorAssetLibrary.save_directory("/Game", only_if_is_dirty=False, recursive=True)
    unreal.log("Demo03_BuffDebuff: All assets generated successfully!")


if __name__ == "__main__":
    main()
