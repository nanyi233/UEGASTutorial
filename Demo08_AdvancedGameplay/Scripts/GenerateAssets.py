import unreal

asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
eal = unreal.EditorAssetLibrary

def make_key(name):
    k = unreal.Key()
    k.import_text(name)
    return k

def ensure_dir(path):
    if not eal.does_directory_exist(path):
        eal.make_directory(path)

def get_or_create_input_action(path, name, value_type):
    full = f"{path}/{name}"
    ia = unreal.load_asset(full)
    if not ia:
        factory = unreal.DataAssetFactory()
        factory.set_editor_property("data_asset_class", unreal.InputAction)
        ia = asset_tools.create_asset(name, path, unreal.InputAction, factory)
    ia.set_editor_property("value_type", value_type)
    eal.save_loaded_asset(ia)
    return ia

def get_or_create_imc(path, name, actions):
    full = f"{path}/{name}"
    imc = unreal.load_asset(full)
    if not imc:
        factory = unreal.DataAssetFactory()
        factory.set_editor_property("data_asset_class", unreal.InputMappingContext)
        imc = asset_tools.create_asset(name, path, unreal.InputMappingContext, factory)
    imc.unmap_all()

    m_w = imc.map_key(actions["Move"], make_key("W"))
    sw_w = unreal.InputModifierSwizzleAxis(outer=imc)
    sw_w.set_editor_property("order", unreal.InputAxisSwizzle.YXZ)
    m_w.set_editor_property("modifiers", [sw_w])

    m_s = imc.map_key(actions["Move"], make_key("S"))
    sw_s = unreal.InputModifierSwizzleAxis(outer=imc)
    sw_s.set_editor_property("order", unreal.InputAxisSwizzle.YXZ)
    neg_s = unreal.InputModifierNegate(outer=imc)
    m_s.set_editor_property("modifiers", [sw_s, neg_s])

    imc.map_key(actions["Move"], make_key("D"))
    m_a = imc.map_key(actions["Move"], make_key("A"))
    m_a.set_editor_property("modifiers", [unreal.InputModifierNegate(outer=imc)])

    m_look = imc.map_key(actions["Look"], make_key("Mouse2D"))
    neg_y = unreal.InputModifierNegate(outer=imc)
    neg_y.set_editor_property("x", False)
    neg_y.set_editor_property("y", True)
    neg_y.set_editor_property("z", False)
    m_look.set_editor_property("modifiers", [neg_y])

    imc.map_key(actions["LightCombo"], make_key("LeftMouseButton"))
    imc.map_key(actions["LightCombo"], make_key("One"))
    imc.map_key(actions["FireBurst"], make_key("RightMouseButton"))
    imc.map_key(actions["FireBurst"], make_key("Two"))
    imc.map_key(actions["FrostWave"], make_key("Q"))
    imc.map_key(actions["FrostWave"], make_key("Three"))
    imc.map_key(actions["StormStrike"], make_key("E"))
    imc.map_key(actions["StormStrike"], make_key("Four"))
    imc.map_key(actions["DodgeShield"], make_key("LeftShift"))
    imc.map_key(actions["DodgeShield"], make_key("Five"))
    imc.map_key(actions["Restart"], make_key("R"))

    eal.save_loaded_asset(imc)
    return imc

def get_or_create_bp(path, name, parent_cls):
    full = f"{path}/{name}"
    bp = unreal.load_asset(full)
    if not bp:
        factory = unreal.BlueprintFactory()
        factory.set_editor_property("parent_class", parent_cls)
        bp = asset_tools.create_asset(name, path, unreal.Blueprint, factory)
    unreal.BlueprintEditorLibrary.compile_blueprint(bp)
    eal.save_loaded_asset(bp)
    return bp

def build_map():
    ensure_dir("/Game/Maps")
    level_sub = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    actor_sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    level_sub.new_level("/Game/Maps/Map_Demo08")

    # Boss Arena Floor
    cube_mesh = unreal.load_asset("/Engine/BasicShapes/Cube.Cube")
    cyl_mesh = unreal.load_asset("/Engine/BasicShapes/Cylinder.Cylinder")

    floor = actor_sub.spawn_actor_from_class(unreal.StaticMeshActor, unreal.Vector(0, 0, -50))
    floor.set_actor_label("BossArenaFloor")
    floor.static_mesh_component.set_static_mesh(cube_mesh)
    floor.set_actor_scale3d(unreal.Vector(34.0, 34.0, 1.0))

    # 8 Circular Arena Pillars
    import math
    for i in range(8):
        angle = i * (2.0 * math.pi / 8.0)
        px = math.cos(angle) * 1150.0
        py = math.sin(angle) * 1150.0
        pillar = actor_sub.spawn_actor_from_class(unreal.StaticMeshActor, unreal.Vector(px, py, 200))
        pillar.set_actor_label(f"ArenaPillar_{i+1}")
        pillar.static_mesh_component.set_static_mesh(cyl_mesh)
        pillar.set_actor_scale3d(unreal.Vector(1.3, 1.3, 4.2))

    # Dramatic Boss Arena Lighting
    sun = actor_sub.spawn_actor_from_class(unreal.DirectionalLight, unreal.Vector(0, 0, 700), unreal.Rotator(-42, -30, 0))
    sun.set_actor_label("SunLight")
    actor_sub.spawn_actor_from_class(unreal.SkyLight, unreal.Vector(0, 0, 500)).set_actor_label("SkyLight")
    actor_sub.spawn_actor_from_class(unreal.SkyAtmosphere, unreal.Vector(0, 0, 0)).set_actor_label("SkyAtmosphere")

    # PlayerStart facing Boss
    ps = actor_sub.spawn_actor_from_class(unreal.PlayerStart, unreal.Vector(-520, 0, 110), unreal.Rotator(0, 0, 0))
    ps.set_actor_label("PlayerStart")

    # Place Boss Actor
    boss_cls = unreal.load_class(None, "/Script/Demo08_AdvancedGameplay.AdvancedBossCharacter")
    boss = actor_sub.spawn_actor_from_class(boss_cls, unreal.Vector(620, 0, 110), unreal.Rotator(0, 180, 0))
    boss.set_actor_label("ArchonOfTheElements")

    # Set GameMode Override
    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    gm_cls = unreal.load_class(None, "/Script/Demo08_AdvancedGameplay.AdvancedGameMode")
    world.get_world_settings().set_editor_property("default_game_mode", gm_cls)

    level_sub.save_current_level()

ensure_dir("/Game/Input")
ensure_dir("/Game/Blueprints")

actions = {
    "Move": get_or_create_input_action("/Game/Input", "IA_Move", unreal.InputActionValueType.AXIS2D),
    "Look": get_or_create_input_action("/Game/Input", "IA_Look", unreal.InputActionValueType.AXIS2D),
    "LightCombo": get_or_create_input_action("/Game/Input", "IA_LightCombo", unreal.InputActionValueType.BOOLEAN),
    "FireBurst": get_or_create_input_action("/Game/Input", "IA_FireBurst", unreal.InputActionValueType.BOOLEAN),
    "FrostWave": get_or_create_input_action("/Game/Input", "IA_FrostWave", unreal.InputActionValueType.BOOLEAN),
    "StormStrike": get_or_create_input_action("/Game/Input", "IA_StormStrike", unreal.InputActionValueType.BOOLEAN),
    "DodgeShield": get_or_create_input_action("/Game/Input", "IA_DodgeShield", unreal.InputActionValueType.BOOLEAN),
    "Restart": get_or_create_input_action("/Game/Input", "IA_Restart", unreal.InputActionValueType.BOOLEAN),
}
get_or_create_imc("/Game/Input", "IMC_Demo08", actions)

get_or_create_bp("/Game/Blueprints", "BP_AdvancedPlayer", unreal.load_class(None, "/Script/Demo08_AdvancedGameplay.AdvancedPlayerCharacter"))
get_or_create_bp("/Game/Blueprints", "BP_AdvancedBoss", unreal.load_class(None, "/Script/Demo08_AdvancedGameplay.AdvancedBossCharacter"))
get_or_create_bp("/Game/Blueprints", "BP_AdvancedGameMode", unreal.load_class(None, "/Script/Demo08_AdvancedGameplay.AdvancedGameMode"))

build_map()
unreal.log("Demo08_AdvancedGameplay: All assets generated successfully!")
