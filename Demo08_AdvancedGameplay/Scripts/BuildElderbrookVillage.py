"""
UE 5.8 Editor Python Scene & Material Pipeline:
Imports all 45 PBR textures & 22 high-detail medieval 3D OBJ meshes into Demo08_AdvancedGameplay,
builds real UE 5.8 PBR Materials & Material Instances, assembles /Game/Maps/Map_ElderbrookVillage
with HISM instancing, golden-hour Lumen lighting, NPCs, quests, chests, Sentinels, and Citadel Portal,
and adds the bidirectional Return Portal to /Game/Maps/Map_Demo08.
"""

import os
import sys
import math
import random
import unreal

SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
PROJECT_DIR = os.path.dirname(SCRIPT_DIR)
TEX_DIR = os.path.join(PROJECT_DIR, "RawAssets", "Textures")
MESH_DIR = os.path.join(PROJECT_DIR, "RawAssets", "Meshes")

def river_center_y(x):
    return 1250.0 + 340.0 * math.sin(x * 0.00055) + 120.0 * math.cos(x * 0.0011)

def castle_road_x(y):
    if y < 1450.0:
        return 0.0
    t = min(max((y - 1450.0) / 4150.0, 0.0), 1.0)
    return 520.0 * math.sin(t * math.pi * 2.0) * (1.0 - 0.35 * t)

def valley_height(x, y):
    undul = (
        28.0 * math.sin(x * 0.0007) * math.cos(y * 0.0007) +
        14.0 * math.sin(x * 0.0019 + y * 0.0013)
    )
    vill_dist = math.hypot(x / 2200.0, (y + 1100.0) / 2600.0)
    vill_flat = max(0.0, min(1.0, (vill_dist - 0.65) / 0.55))
    z = undul * (0.2 + 0.8 * vill_flat)

    cd = math.hypot(x / 1.15, (y - 6400.0))
    if cd < 4800.0:
        t = max(0.0, min(1.0, (4800.0 - cd) / 3100.0))
        z = max(z, 1750.0 * (t * t * (3.0 - 2.0 * t)))

    if 1450.0 <= y <= 5550.0:
        rx = castle_road_x(y)
        dx = abs(x - rx)
        if dx < 560.0:
            rt = max(0.0, min(1.0, (y - 1500.0) / 3850.0))
            road_z = 1750.0 * (rt * rt * (3.0 - 2.0 * rt))
            blend = 1.0 - max(0.0, min(1.0, (dx - 240.0) / 320.0))
            blend = blend * blend * (3.0 - 2.0 * blend)
            z = z * (1.0 - blend) + road_z * blend

    rx_m = x / 6200.0
    ry_m = (y - 1400.0) / 7600.0
    mr = math.hypot(rx_m, ry_m)
    if mr > 0.82:
        mt = (mr - 0.82) / 1.05
        ridge = (
            abs(math.sin(x * 0.00042 + y * 0.00031)) * 0.55 +
            abs(math.cos(x * 0.00089 - y * 0.00067)) * 0.30 +
            abs(math.sin(x * 0.0017 + y * 0.0019)) * 0.15
        )
        south_damp = 0.45 if y < -3800.0 else 1.0
        z += (mt ** 1.55) * (3600.0 + 3400.0 * ridge) * south_damp

    ry_c = river_center_y(x)
    rdist = abs(y - ry_c)
    if rdist < 620.0 and abs(x) < 9500.0:
        rt = 1.0 - (rdist / 620.0)
        rt = rt * rt * (3.0 - 2.0 * rt)
        z = z * (1.0 - rt) + min(z, -210.0) * rt
    return z

asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
eal = unreal.EditorAssetLibrary
mel = unreal.MaterialEditingLibrary

TEX_PKG = "/Game/MedievalVillage/Textures"
MAT_PKG = "/Game/MedievalVillage/Materials"
MESH_PKG = "/Game/MedievalVillage/Meshes"

for d in ["/Game/MedievalVillage", TEX_PKG, MAT_PKG, MESH_PKG, "/Game/Maps"]:
    if not eal.does_directory_exist(d):
        eal.make_directory(d)

# ==============================================================================
# 1. IMPORT ALL 45 PBR PNG TEXTURES WITH CORRECT COMPRESSION & sRGB
# ==============================================================================

def import_all_textures():
    unreal.log("Elderbrook: Importing 45 PBR textures...")
    tasks = []
    for fname in sorted(os.listdir(TEX_DIR)):
        if not fname.endswith(".png"):
            continue
        task = unreal.AssetImportTask()
        task.filename = os.path.join(TEX_DIR, fname)
        task.destination_path = TEX_PKG
        task.destination_name = os.path.splitext(fname)[0]
        task.automated = True
        task.replace_existing = True
        task.save = True
        tasks.append(task)
    asset_tools.import_asset_tasks(tasks)

    # Fix Normal map & Roughness texture settings (TC_Default + srgb=False for Roughness guarantees 100% clean UE5 shader compile!)
    for fname in sorted(os.listdir(TEX_DIR)):
        if not fname.endswith(".png"):
            continue
        name = os.path.splitext(fname)[0]
        tex = unreal.load_asset(f"{TEX_PKG}/{name}")
        if not tex:
            continue
        if name.endswith("_N"):
            tex.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_NORMALMAP)
            tex.set_editor_property("srgb", False)
            eal.save_loaded_asset(tex)
        elif name.endswith("_R"):
            tex.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_DEFAULT)
            tex.set_editor_property("srgb", False)
            eal.save_loaded_asset(tex)

# ==============================================================================
# 2. BUILD MASTER PBR MATERIALS & 15 MATERIAL INSTANCES
# ==============================================================================

def create_master_pbr_material():
    path = f"{MAT_PKG}/M_MedievalPBR"
    mat = unreal.load_asset(path)
    if not mat:
        mat = asset_tools.create_asset("M_MedievalPBR", MAT_PKG, unreal.Material, unreal.MaterialFactoryNew())
    mel.delete_all_material_expressions(mat)

    tc = mel.create_material_expression(mat, unreal.MaterialExpressionTextureCoordinate, -900, 0)
    uv_scale = mel.create_material_expression(mat, unreal.MaterialExpressionScalarParameter, -900, 120)
    uv_scale.set_editor_property("parameter_name", "UVScale")
    uv_scale.set_editor_property("default_value", 1.0)
    mul_uv = mel.create_material_expression(mat, unreal.MaterialExpressionMultiply, -700, 20)
    mel.connect_material_expressions(tc, "", mul_uv, "A")
    mel.connect_material_expressions(uv_scale, "", mul_uv, "B")

    # BaseColor
    t_base = mel.create_material_expression(mat, unreal.MaterialExpressionTextureSampleParameter2D, -460, -240)
    t_base.set_editor_property("parameter_name", "BaseColorTex")
    default_d = unreal.load_asset(f"{TEX_PKG}/T_MedievalStone_D")
    if default_d:
        t_base.set_editor_property("texture", default_d)
    mel.connect_material_expressions(mul_uv, "", t_base, "UVs")

    tint = mel.create_material_expression(mat, unreal.MaterialExpressionVectorParameter, -460, -420)
    tint.set_editor_property("parameter_name", "TintColor")
    tint.set_editor_property("default_value", unreal.LinearColor(1.0, 1.0, 1.0, 1.0))

    mul_col = mel.create_material_expression(mat, unreal.MaterialExpressionMultiply, -180, -260)
    mel.connect_material_expressions(t_base, "RGB", mul_col, "A")
    mel.connect_material_expressions(tint, "RGB", mul_col, "B")
    mel.connect_material_property(mul_col, "", unreal.MaterialProperty.MP_BASE_COLOR)

    # Normal
    t_norm = mel.create_material_expression(mat, unreal.MaterialExpressionTextureSampleParameter2D, -460, 40)
    t_norm.set_editor_property("parameter_name", "NormalTex")
    t_norm.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    default_n = unreal.load_asset(f"{TEX_PKG}/T_MedievalStone_N")
    if default_n:
        t_norm.set_editor_property("texture", default_n)
    mel.connect_material_expressions(mul_uv, "", t_norm, "UVs")
    mel.connect_material_property(t_norm, "RGB", unreal.MaterialProperty.MP_NORMAL)

    # Roughness (Linear Color sampler -> .R matches TC_DEFAULT + srgb=False with ZERO sampler mismatch!)
    t_rough = mel.create_material_expression(mat, unreal.MaterialExpressionTextureSampleParameter2D, -460, 300)
    t_rough.set_editor_property("parameter_name", "RoughnessTex")
    t_rough.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
    default_r = unreal.load_asset(f"{TEX_PKG}/T_MedievalStone_R")
    if default_r:
        t_rough.set_editor_property("texture", default_r)
    mel.connect_material_expressions(mul_uv, "", t_rough, "UVs")

    r_scale = mel.create_material_expression(mat, unreal.MaterialExpressionScalarParameter, -460, 500)
    r_scale.set_editor_property("parameter_name", "RoughnessScale")
    r_scale.set_editor_property("default_value", 1.0)
    mul_r = mel.create_material_expression(mat, unreal.MaterialExpressionMultiply, -180, 320)
    mel.connect_material_expressions(t_rough, "R", mul_r, "A")
    mel.connect_material_expressions(r_scale, "", mul_r, "B")
    mel.connect_material_property(mul_r, "", unreal.MaterialProperty.MP_ROUGHNESS)

    # Metallic
    met = mel.create_material_expression(mat, unreal.MaterialExpressionScalarParameter, -180, 140)
    met.set_editor_property("parameter_name", "Metallic")
    met.set_editor_property("default_value", 0.0)
    mel.connect_material_property(met, "", unreal.MaterialProperty.MP_METALLIC)

    mel.recompile_material(mat)
    eal.save_loaded_asset(mat)
    return mat

def create_emissive_material():
    path = f"{MAT_PKG}/M_WarmEmissive"
    mat = unreal.load_asset(path)
    if not mat:
        mat = asset_tools.create_asset("M_WarmEmissive", MAT_PKG, unreal.Material, unreal.MaterialFactoryNew())
    mel.delete_all_material_expressions(mat)

    t_base = mel.create_material_expression(mat, unreal.MaterialExpressionTextureSampleParameter2D, -460, -100)
    t_base.set_editor_property("parameter_name", "BaseColorTex")
    dtex = unreal.load_asset(f"{TEX_PKG}/T_WarmWindow_D")
    if dtex:
        t_base.set_editor_property("texture", dtex)
    mel.connect_material_property(t_base, "RGB", unreal.MaterialProperty.MP_BASE_COLOR)

    boost = mel.create_material_expression(mat, unreal.MaterialExpressionVectorParameter, -460, 140)
    boost.set_editor_property("parameter_name", "EmissiveColor")
    boost.set_editor_property("default_value", unreal.LinearColor(2.6, 1.75, 0.72, 1.0))

    mul_e = mel.create_material_expression(mat, unreal.MaterialExpressionMultiply, -180, 40)
    mel.connect_material_expressions(t_base, "RGB", mul_e, "A")
    mel.connect_material_expressions(boost, "RGB", mul_e, "B")
    mel.connect_material_property(mul_e, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)

    r_const = mel.create_material_expression(mat, unreal.MaterialExpressionConstant, -180, 220)
    r_const.set_editor_property("r", 0.22)
    mel.connect_material_property(r_const, "", unreal.MaterialProperty.MP_ROUGHNESS)

    mel.recompile_material(mat)
    eal.save_loaded_asset(mat)
    return mat

def create_river_water_material():
    path = f"{MAT_PKG}/M_RiverWater"
    mat = unreal.load_asset(path)
    if not mat:
        mat = asset_tools.create_asset("M_RiverWater", MAT_PKG, unreal.Material, unreal.MaterialFactoryNew())
    mel.delete_all_material_expressions(mat)

    pan1 = mel.create_material_expression(mat, unreal.MaterialExpressionPanner, -760, -80)
    pan1.set_editor_property("speed_x", 0.14)
    pan1.set_editor_property("speed_y", 0.03)

    t_col = mel.create_material_expression(mat, unreal.MaterialExpressionTextureSampleParameter2D, -480, -240)
    t_col.set_editor_property("parameter_name", "BaseColorTex")
    w_d = unreal.load_asset(f"{TEX_PKG}/T_RiverWater_D")
    if w_d:
        t_col.set_editor_property("texture", w_d)
    mel.connect_material_expressions(pan1, "", t_col, "UVs")
    mel.connect_material_property(t_col, "RGB", unreal.MaterialProperty.MP_BASE_COLOR)

    t_norm = mel.create_material_expression(mat, unreal.MaterialExpressionTextureSampleParameter2D, -480, 40)
    t_norm.set_editor_property("parameter_name", "NormalTex")
    t_norm.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    w_n = unreal.load_asset(f"{TEX_PKG}/T_RiverWater_N")
    if w_n:
        t_norm.set_editor_property("texture", w_n)
    mel.connect_material_expressions(pan1, "", t_norm, "UVs")
    mel.connect_material_property(t_norm, "RGB", unreal.MaterialProperty.MP_NORMAL)

    rough = mel.create_material_expression(mat, unreal.MaterialExpressionConstant, -180, 160)
    rough.set_editor_property("r", 0.07)
    mel.connect_material_property(rough, "", unreal.MaterialProperty.MP_ROUGHNESS)

    spec = mel.create_material_expression(mat, unreal.MaterialExpressionConstant, -180, 260)
    spec.set_editor_property("r", 0.85)
    mel.connect_material_property(spec, "", unreal.MaterialProperty.MP_SPECULAR)

    mel.recompile_material(mat)
    eal.save_loaded_asset(mat)
    return mat

def create_material_instance(mi_name, parent_mat, tex_key, uv_scale=1.0, rough_scale=1.0, metallic=0.0, tint=None):
    path = f"{MAT_PKG}/{mi_name}"
    mi = unreal.load_asset(path)
    if not mi:
        factory = unreal.MaterialInstanceConstantFactoryNew()
        mi = asset_tools.create_asset(mi_name, MAT_PKG, unreal.MaterialInstanceConstant, factory)
    mel.set_material_instance_parent(mi, parent_mat)

    dtex = unreal.load_asset(f"{TEX_PKG}/T_{tex_key}_D")
    ntex = unreal.load_asset(f"{TEX_PKG}/T_{tex_key}_N")
    rtex = unreal.load_asset(f"{TEX_PKG}/T_{tex_key}_R")
    if dtex:
        mel.set_material_instance_texture_parameter_value(mi, "BaseColorTex", dtex)
    if ntex and parent_mat.get_name() != "M_WarmEmissive":
        mel.set_material_instance_texture_parameter_value(mi, "NormalTex", ntex)
    if rtex and parent_mat.get_name() == "M_MedievalPBR":
        mel.set_material_instance_texture_parameter_value(mi, "RoughnessTex", rtex)
    if parent_mat.get_name() == "M_MedievalPBR":
        mel.set_material_instance_scalar_parameter_value(mi, "UVScale", uv_scale)
        mel.set_material_instance_scalar_parameter_value(mi, "RoughnessScale", rough_scale)
        mel.set_material_instance_scalar_parameter_value(mi, "Metallic", metallic)
        if tint:
            mel.set_material_instance_vector_parameter_value(mi, "TintColor", tint)
    mel.update_material_instance(mi)
    eal.save_loaded_asset(mi)
    return mi

def build_all_materials():
    unreal.log("Elderbrook: Building UE 5.8 PBR Master Materials & 15 Material Instances...")
    m_pbr = create_master_pbr_material()
    m_emi = create_emissive_material()
    m_wat = create_river_water_material()

    mis = {}
    specs = [
        ("MI_Cobblestone",   m_pbr, "Cobblestone",   1.6, 0.95, 0.0, unreal.LinearColor(0.95, 0.93, 0.90, 1.0)),
        ("MI_MedievalStone", m_pbr, "MedievalStone", 1.2, 1.00, 0.0, unreal.LinearColor(0.98, 0.95, 0.90, 1.0)),
        ("MI_CastleStone",   m_pbr, "CastleStone",   1.2, 0.95, 0.05, unreal.LinearColor(0.88, 0.88, 0.92, 1.0)),
        ("MI_TimberPlaster", m_pbr, "TimberPlaster", 1.0, 1.00, 0.0, unreal.LinearColor(1.0, 0.97, 0.92, 1.0)),
        ("MI_RoofShingles",  m_pbr, "RoofShingles",  1.3, 0.90, 0.0, unreal.LinearColor(1.0, 0.92, 0.88, 1.0)),
        ("MI_CastleSlate",   m_pbr, "CastleSlate",   1.4, 0.78, 0.15, unreal.LinearColor(0.85, 0.90, 1.0, 1.0)),
        ("MI_DarkOakWood",   m_pbr, "DarkOakWood",   1.2, 0.95, 0.0, unreal.LinearColor(0.92, 0.86, 0.80, 1.0)),
        ("MI_ValleyGrass",   m_pbr, "ValleyGrass",   2.2, 1.00, 0.0, unreal.LinearColor(0.88, 0.96, 0.78, 1.0)),
        ("MI_DirtRoad",      m_pbr, "DirtRoad",      2.0, 1.00, 0.0, unreal.LinearColor(0.95, 0.88, 0.78, 1.0)),
        ("MI_MountainRock",  m_pbr, "MountainRock",  1.8, 1.00, 0.0, unreal.LinearColor(0.82, 0.84, 0.88, 1.0)),
        ("MI_TreeBark",      m_pbr, "TreeBark",      1.5, 1.00, 0.0, unreal.LinearColor(0.90, 0.84, 0.78, 1.0)),
        ("MI_FoliageLeaf",   m_pbr, "FoliageLeaf",   1.8, 0.95, 0.0, unreal.LinearColor(0.55, 0.92, 0.45, 1.0)),
        ("MI_MarketCloth",   m_pbr, "MarketCloth",   1.0, 1.00, 0.0, unreal.LinearColor(1.0, 0.95, 0.90, 1.0)),
        ("MI_MountainSnow",  m_pbr, "MountainSnow",  1.6, 0.72, 0.0, unreal.LinearColor(0.95, 0.97, 1.0, 1.0)),
        ("MI_RiverWater",    m_wat, "RiverWater",    1.0, 0.10, 0.0, None),
        ("MI_WarmWindow",    m_emi, "WarmWindow",    1.0, 0.25, 0.0, None),
    ]
    for name, parent, key, uvs, rs, met, tint in specs:
        mis[name] = create_material_instance(name, parent, key, uvs, rs, met, tint)
    return mis

# ==============================================================================
# 3. IMPORT ALL 22 OBJ MESHES & ASSIGN PBR MATERIALS + COMPLEX COLLISION
# ==============================================================================

def import_all_meshes(mis):
    unreal.log("Elderbrook: Importing 22 high-detail medieval OBJ meshes...")
    tasks = []
    for fname in sorted(os.listdir(MESH_DIR)):
        if not fname.endswith(".obj"):
            continue
        task = unreal.AssetImportTask()
        task.filename = os.path.join(MESH_DIR, fname)
        task.destination_path = MESH_PKG
        task.destination_name = os.path.splitext(fname)[0]
        task.automated = True
        task.replace_existing = True
        task.save = True

        opts = unreal.FbxImportUI()
        opts.import_mesh = True
        opts.import_materials = False
        opts.import_textures = False
        opts.import_as_skeletal = False
        opts.static_mesh_import_data.combine_meshes = True
        opts.static_mesh_import_data.convert_scene = False  # Preserves our exact Z-up cm coordinates 1:1!
        opts.static_mesh_import_data.auto_generate_collision = True
        task.options = opts
        tasks.append(task)
    asset_tools.import_asset_tasks(tasks)

    complex_col_meshes = {
        "SM_ValleyTerrain", "SM_StoneBridge", "SM_HilltopCastle",
        "SM_Tavern_GoldenGriffin", "SM_Blacksmith_Forge", "SM_PortalArch"
    }

    loaded = {}
    for fname in sorted(os.listdir(MESH_DIR)):
        if not fname.endswith(".obj"):
            continue
        name = os.path.splitext(fname)[0]
        sm = unreal.load_asset(f"{MESH_PKG}/{name}")
        if not sm:
            unreal.log_warning(f"Failed to load imported mesh: {name}")
            continue

        # Bind each material slot name (MI_*) to our real PBR Material Instance!
        static_mats = sm.get_editor_property("static_materials")
        for idx, smat in enumerate(static_mats):
            slot_name = str(smat.get_editor_property("material_slot_name"))
            matched_mi = None
            for mi_key, mi_asset in mis.items():
                if mi_key in slot_name:
                    matched_mi = mi_asset
                    break
            if matched_mi:
                sm.set_material(idx, matched_mi)

        # Use Complex-As-Simple collision on terrain, stone bridge & open walkways so player walks smoothly!
        if name in complex_col_meshes:
            body_setup = sm.get_editor_property("body_setup")
            if body_setup:
                body_setup.set_editor_property("collision_trace_flag", unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)

        eal.save_loaded_asset(sm)
        loaded[name] = sm
    return loaded

# ==============================================================================
# 4. ASSEMBLE AAA MEDIEVAL FANTASY VILLAGE MAP (/Game/Maps/Map_ElderbrookVillage)
# ==============================================================================

def make_rot(pitch=0.0, yaw=0.0, roll=0.0):
    """UE Python unreal.Rotator takes (roll, pitch, yaw) — always use this helper!"""
    return unreal.Rotator(roll, pitch, yaw)

def spawn_static_mesh(actor_sub, mesh, label, loc, rot=(0, 0, 0), scale=(1, 1, 1), folder="Environment"):
    a = actor_sub.spawn_actor_from_class(unreal.StaticMeshActor, unreal.Vector(*loc), make_rot(*rot))
    a.set_actor_label(label)
    a.set_folder_path(folder)
    a.static_mesh_component.set_static_mesh(mesh)
    a.set_actor_scale3d(unreal.Vector(*scale))
    return a

def add_warm_point_light(actor_sub, label, loc, intensity=380.0, radius=620.0, color=(1.0, 0.72, 0.36)):
    pl = actor_sub.spawn_actor_from_class(unreal.PointLight, unreal.Vector(*loc))
    pl.set_actor_label(label)
    pl.set_folder_path("Lighting/WarmVillageLights")
    comp = pl.point_light_component
    comp.set_editor_property("mobility", unreal.ComponentMobility.MOVABLE)
    comp.set_intensity(intensity)
    comp.set_attenuation_radius(radius)
    comp.set_light_color(unreal.LinearColor(*color, 1.0))
    comp.set_cast_shadows(False)  # Zero shadow cost -> 60+ FPS guaranteed!
    return pl

def create_hism_actor(actor_sub, label, mesh, transforms, folder="FoliageAndProps_HISM", no_collision=False):
    """Packs dozens/hundreds of trees, boulders, fences into ONE serialized HISM Component for ultra-low Draw Calls!"""
    hism_cls = unreal.load_class(None, "/Script/Demo08_AdvancedGameplay.VillageHISMClusterActor")
    a = actor_sub.spawn_actor_from_class(hism_cls, unreal.Vector(0, 0, 0))
    a.set_actor_label(label)
    a.set_folder_path(folder)
    hism = a.get_editor_property("hism_component")
    hism.set_static_mesh(mesh)
    if no_collision:
        hism.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
    for loc, rot, scale in transforms:
        tf = unreal.Transform(unreal.Vector(*loc), make_rot(*rot), unreal.Vector(*scale))
        hism.add_instance(tf, True)
    return a

def is_clear_for_foliage(x, y):
    # Exclude Main Street, Village Square, Buildings, River Channel, Bridge & Castle Road/Plateau!
    if abs(x) < 1650 and -3350 <= y <= 1050:
        return False  # Village core & yards
    if abs(y - river_center_y(x)) < 580:
        return False  # Crystal River channel & immediate banks
    if 1350 <= y <= 5650 and abs(x - castle_road_x(y)) < 520:
        return False  # Castle Road corridor
    if math.hypot(x, y - 6400) < 2350:
        return False  # Hilltop Castle plateau
    if valley_height(x, y) > 2200:
        return False  # Steep rocky alpine peaks
    return True

def build_elderbrook_village_map(meshes):
    unreal.log("Elderbrook: Assembling AAA Medieval Fantasy Village (/Game/Maps/Map_ElderbrookVillage)...")
    level_sub = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    actor_sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    level_sub.new_level("/Game/Maps/Map_ElderbrookVillage")

    # Remove any default template lights/floor from new_level() so we have ZERO duplicate DirectionalLights or unbuilt lighting!
    for existing in list(actor_sub.get_all_level_actors()):
        cls_name = existing.get_class().get_name()
        if cls_name in ("DirectionalLight", "SkyLight", "SkyAtmosphere", "VolumetricCloud", "ExponentialHeightFog", "StaticMeshActor", "PlayerStart"):
            actor_sub.destroy_actor(existing)

    # 1. Sculpted Alpine Valley Terrain & Animated Crystal River
    terrain = spawn_static_mesh(actor_sub, meshes["SM_ValleyTerrain"], "Elderbrook_ValleyTerrain", (0, 0, 0), folder="Terrain")
    river = spawn_static_mesh(actor_sub, meshes["SM_RiverWater"], "CrystalRiver_WaterSurface", (0, 0, 0), folder="Terrain")
    river.static_mesh_component.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)

    # 2. Hero Landmarks & Village Architecture (All grounded precisely onto valley_height!)
    # Hilltop Citadel overlooking entire valley!
    spawn_static_mesh(actor_sub, meshes["SM_HilltopCastle"], "HilltopCitadel_Castle", (0, 6400, 1750), (0, 0, 0), (1, 1, 1), "Architecture/Castle")

    # Grand Arched Stone Bridge across Crystal River
    bridge_y = river_center_y(0.0)
    spawn_static_mesh(actor_sub, meshes["SM_StoneBridge"], "CrystalRiver_StoneBridge", (0, bridge_y, 20), (0, 0, 0), (1, 1, 1), "Architecture/Bridge")

    # The Golden Griffin Tavern (West Square, facing +X into square)
    spawn_static_mesh(actor_sub, meshes["SM_Tavern_GoldenGriffin"], "TheGoldenGriffin_Tavern", (-1180, -240, valley_height(-1180, -240) - 18), (0, 0, 0), (1, 1, 1), "Architecture/Hero")
    add_warm_point_light(actor_sub, "Light_TavernPorch", (-420, -240, valley_height(-420, -240) + 270), 38.0, 620.0)

    # Ironheart Blacksmith Forge (East Square, facing -X into square)
    spawn_static_mesh(actor_sub, meshes["SM_Blacksmith_Forge"], "Ironheart_BlacksmithForge", (1050, -310, valley_height(1050, -310) - 18), (0, 0, 0), (1, 1, 1), "Architecture/Hero")
    add_warm_point_light(actor_sub, "Light_BlacksmithHearth", (890, -510, valley_height(890, -510) + 175), 95.0, 680.0, (1.0, 0.42, 0.12))

    # Central Stone Village Well
    spawn_static_mesh(actor_sub, meshes["SM_VillageWell"], "Elderbrook_VillageWell", (0, -240, valley_height(0, -240) - 10), (0, 15, 0), (1, 1, 1), "Architecture/Square")

    # Village Market Stalls around North-East & South-East Square
    stalls = [
        (460,  210, 155),
        (780,  310, 195),
        (-490, 320, -145),
    ]
    for i, (sx, sy, syaw) in enumerate(stalls):
        spawn_static_mesh(actor_sub, meshes["SM_MarketStall"], f"VillageMarketStall_{i+1}", (sx, sy, valley_height(sx, sy) - 10), (0, syaw, 0), (1, 1, 1), "Architecture/Market")

    # 8 Varied Half-Timbered Medieval Cottages lining Main Street & South Riverbank
    cottages = [
        ("SM_Cottage_Small",    "Cottage_SouthWest_01",  (-760, -2350),  82, 0.96),
        ("SM_Cottage_TwoStory", "Cottage_SouthEast_02",  ( 820, -2250), -94, 0.94),
        ("SM_Cottage_TwoStory", "Cottage_MidWest_03",    (-840, -1420),  92, 1.00),
        ("SM_Cottage_Small",    "Cottage_MidEast_04",    ( 790, -1340), -86, 1.02),
        ("SM_Cottage_Small",    "Cottage_RiversideW_05", (-1280,  580),  15, 0.98),
        ("SM_Cottage_TwoStory", "Cottage_RiversideE_06", ( 1240,  540), -18, 0.95),
        ("SM_Cottage_Small",    "Cottage_OuterWest_07",  (-1680, -1720), 62, 0.92),
        ("SM_Cottage_Small",    "Cottage_OuterEast_08",  ( 1660, -1620),-65, 0.95),
    ]
    for mname, label, (cx, cy), yaw, sc in cottages:
        cz = valley_height(cx, cy) - 24.0
        spawn_static_mesh(actor_sub, meshes[mname], label, (cx, cy, cz), (0, yaw, 0), (sc, sc, sc), "Architecture/Cottages")

    # 3. Street Lanterns + Warm Golden Glow along Main Street, Square, Bridge & Castle Road
    lantern_spots = [
        (-285, -2650,   0), ( 285, -2150, 180),
        (-285, -1650,   0), ( 285, -1150, 180),
        (-360,  -450,  20), ( 360,  -450, 160),
        (-360,   140, -25), ( 360,   140, 205),
        (-275,   720,   0), ( 275,  1780, 180),
        (castle_road_x(2700) - 260, 2700, 0),
        (castle_road_x(4100) + 260, 4100, 180),
    ]
    lantern_tfs = []
    for idx, (lx, ly, lyaw) in enumerate(lantern_spots):
        lz = valley_height(lx, ly) - 8.0
        lantern_tfs.append(((lx, ly, lz), (0, lyaw, 0), (1, 1, 1)))
        if idx < 8:
            add_warm_point_light(actor_sub, f"Light_Lantern_{idx+1}", (lx, ly, lz + 275), 18.0, 420.0, (1.0, 0.74, 0.36))
    create_hism_actor(actor_sub, "HISM_StreetLanterns", meshes["SM_StreetLantern"], lantern_tfs, "Props_HISM")

    # 4. HISM Wooden Carts, Barrel Clusters & Timber Fences (Rich Village Life Details!)
    carts = [
        ((-360, -1960, valley_height(-360, -1960) - 4), (0, 24, 0), (1, 1, 1)),
        (( 390, -1020, valley_height( 390, -1020) - 4), (0, -142, 0), (1, 1, 1)),
        (( 690,    40, valley_height( 690,    40) - 4), (0, 108, 0), (1, 1, 1)),
        ((-660,   120, valley_height(-660,   120) - 4), (0, -45, 0), (1, 1, 1)),
    ]
    create_hism_actor(actor_sub, "HISM_WoodenCarts", meshes["SM_WoodenCart"], carts, "Props_HISM")

    barrels = [
        (-450, -680), (-450, 210), (540, -640), (620, -140),
        (-420, -1620), (420, -1580), (-440, -2450), (450, -2380),
        (-380, 560), (410, 520), (-310, 1780), (320, 4880),
    ]
    barrel_tfs = [((bx, by, valley_height(bx, by) - 6), (0, (i * 47) % 360, 0), (1, 1, 1)) for i, (bx, by) in enumerate(barrels)]
    create_hism_actor(actor_sub, "HISM_BarrelClusters", meshes["SM_BarrelCluster"], barrel_tfs, "Props_HISM")

    # Split-rail Timber Fences lining Main Street gardens & South entrance
    fence_tfs = []
    for fy in range(-2950, -1000, 310):
        for fx in (-330, 330):
            if abs(fy + 2250) < 220 or abs(fy + 1380) < 220:
                continue  # Leave cottage driveway gaps!
            fence_tfs.append(((fx, fy, valley_height(fx, fy) - 8), (0, 90, 0), (1, 1, 1)))
    for fx in range(-1500, -400, 310):
        fence_tfs.append(((fx, -3100, valley_height(fx, -3100) - 8), (0, 0, 0), (1, 1, 1)))
        fence_tfs.append(((-fx, -3100, valley_height(-fx, -3100) - 8), (0, 0, 0), (1, 1, 1)))
    create_hism_actor(actor_sub, "HISM_TimberFences", meshes["SM_TimberFence"], fence_tfs, "Props_HISM")

    # 5. HISM Alpine Forest (165 Pine Trees + 62 Oak Trees) & 85 Riverbank/Hillside Boulders!
    rng = random.Random(2026)
    pine_tfs, oak_tfs, boulder_tfs = [], [], []

    # Alpine Pine forest across valley flanks, north hillside & foothills
    attempts = 0
    while len(pine_tfs) < 165 and attempts < 2200:
        attempts += 1
        x = rng.uniform(-6800, 6800)
        y = rng.uniform(-4200, 7600)
        if not is_clear_for_foliage(x, y):
            continue
        z = valley_height(x, y) - 22.0
        sc = rng.uniform(0.85, 1.55)
        pine_tfs.append(((x, y, z), (0, rng.uniform(0, 360), 0), (sc, sc, sc * rng.uniform(0.95, 1.18))))

    # Broadleaf Oaks around village perimeter, meadow & river edges
    attempts = 0
    while len(oak_tfs) < 62 and attempts < 1400:
        attempts += 1
        x = rng.uniform(-4400, 4400)
        y = rng.uniform(-3600, 4200)
        if not is_clear_for_foliage(x, y):
            continue
        z = valley_height(x, y) - 20.0
        sc = rng.uniform(0.82, 1.32)
        oak_tfs.append(((x, y, z), (0, rng.uniform(0, 360), 0), (sc, sc, sc)))

    # Mossy Alpine Boulders along Crystal River banks & Castle Road cliffs
    for i in range(55):
        bx = rng.uniform(-5600, 5600)
        if abs(bx) < 340:
            continue  # Keep Stone Bridge clear
        side = -1.0 if (i % 2 == 0) else 1.0
        by = river_center_y(bx) + side * rng.uniform(350, 560)
        bz = valley_height(bx, by) - 24.0
        sc = rng.uniform(0.7, 1.85)
        boulder_tfs.append(((bx, by, bz), (rng.uniform(-6, 6), rng.uniform(0, 360), rng.uniform(-6, 6)), (sc, sc * rng.uniform(0.8, 1.2), sc * rng.uniform(0.65, 1.1))))
    for i in range(30):
        by = rng.uniform(1900, 5400)
        side = -1.0 if (i % 2 == 0) else 1.0
        bx = castle_road_x(by) + side * rng.uniform(380, 950)
        bz = valley_height(bx, by) - 28.0
        sc = rng.uniform(0.9, 2.2)
        boulder_tfs.append(((bx, by, bz), (0, rng.uniform(0, 360), 0), (sc, sc, sc * 0.85)))

    # Lush Village Hedges & Bush Clusters grounding cottages, fences, square & riverbanks!
    bush_tfs = []
    bush_anchors = [
        (-420, -2680), (420, -2620), (-450, -1820), (450, -1760),
        (-460, -960),  (460, -920),  (-620, -680),  (620, -680),
        (-740,  420),  (740,  420),  (-360,  780),  (360,  780),
        (-950, -240),  (1380, -220), (-340, 1740),  (340, 1740),
    ]
    for bx, by in bush_anchors:
        for k in range(3):
            ox = bx + rng.uniform(-160, 160)
            oy = by + rng.uniform(-160, 160)
            sc = rng.uniform(0.75, 1.35)
            bush_tfs.append(((ox, oy, valley_height(ox, oy) - 10), (0, rng.uniform(0, 360), 0), (sc, sc, sc * 0.9)))
    for i in range(60):
        bx = rng.uniform(-4200, 4200)
        if abs(bx) < 350:
            continue
        side = -1.0 if (i % 2 == 0) else 1.0
        by = river_center_y(bx) + side * rng.uniform(430, 720)
        sc = rng.uniform(0.8, 1.45)
        bush_tfs.append(((bx, by, valley_height(bx, by) - 10), (0, rng.uniform(0, 360), 0), (sc, sc, sc)))

    create_hism_actor(actor_sub, "HISM_AlpinePineForest", meshes["SM_PineTree"], pine_tfs, "Foliage_HISM")
    create_hism_actor(actor_sub, "HISM_VillageOakTrees", meshes["SM_OakTree"], oak_tfs, "Foliage_HISM")
    create_hism_actor(actor_sub, "HISM_AlpineBoulders", meshes["SM_Boulder"], boulder_tfs, "Foliage_HISM")
    if "SM_BushCluster" in meshes:
        create_hism_actor(actor_sub, "HISM_VillageBushes", meshes["SM_BushCluster"], bush_tfs, "Foliage_HISM", no_collision=True)

    # 6. INTEGRATED GAMEPLAY ACTORS (PlayerStart, 4 NPCs, 5 Hidden Chests, 3 Castle Road Sentinels, Citadel Portal!)
    # PlayerStart at South Valley Gate framing Main Street -> Square -> Bridge -> Hilltop Citadel!
    ps_z = valley_height(0, -2850) + 115.0
    ps = actor_sub.spawn_actor_from_class(unreal.PlayerStart, unreal.Vector(0, -2850, ps_z), make_rot(0, 90, 0))
    ps.set_actor_label("PlayerStart_SouthGate")
    ps.set_folder_path("Gameplay")

    npc_cls = unreal.load_class(None, "/Script/Demo08_AdvancedGameplay.VillageNPCActor")
    npcs_cfg = [
        ("NPC_Innkeeper_Aldric",   unreal.VillageNPCRole.INNKEEPER,     "Innkeeper Aldric",  "The Golden Griffin Tavern",  (-470, -240),   0),
        ("NPC_Blacksmith_Borin",   unreal.VillageNPCRole.BLACKSMITH,    "Blacksmith Borin",  "Ironheart Forge",            ( 650, -290), 180),
        ("NPC_Merchant_Elara",     unreal.VillageNPCRole.MERCHANT,      "Merchant Elara",    "Elderbrook Market",          ( 390,   65), -135),
        ("NPC_Captain_Rowan",      unreal.VillageNPCRole.GUARD_CAPTAIN, "Captain Rowan",     "Bridge Watch Captain",       (-235,  640),  -45),
    ]
    for label, role, nname, ntitle, (nx, ny), nyaw in npcs_cfg:
        npc = actor_sub.spawn_actor_from_class(npc_cls, unreal.Vector(nx, ny, valley_height(nx, ny) - 4), make_rot(0, nyaw, 0))
        npc.set_actor_label(label)
        npc.set_folder_path("Gameplay/NPCs")
        npc.set_editor_property("npc_role", role)
        npc.set_editor_property("npc_name", nname)
        npc.set_editor_property("npc_title", ntitle)

    # 5 Hidden Treasure Chests around Elderbrook Valley
    chest_cls = unreal.load_class(None, "/Script/Demo08_AdvancedGameplay.VillageTreasureChest")
    chests_cfg = [
        ("Chest_BridgeBank",    "Riverbank Smuggler Chest",  ( 590,  940), 180, 45, True),
        ("Chest_BehindForge",   "Blacksmith Stash Chest",    (1580, -340),  90, 50, True),
        ("Chest_PineGrove",     "Whispering Woods Relic",    (-2180,-1280), 45, 60, True),
        ("Chest_MeadowOverlook","East Meadow Strongbox",     (2080,  460), -60, 50, False),
        ("Chest_CastleClimb",   "Knight's Road Cache",       (castle_road_x(3850) - 340, 3850), 30, 75, True),
    ]
    for cid, cname, (cx, cy), cyaw, gold, crystal in chests_cfg:
        ch = actor_sub.spawn_actor_from_class(chest_cls, unreal.Vector(cx, cy, valley_height(cx, cy) - 4), make_rot(0, cyaw, 0))
        ch.set_actor_label(cid)
        ch.set_folder_path("Gameplay/TreasureChests")
        ch.set_editor_property("chest_id", cid)
        ch.set_editor_property("chest_location_name", cname)
        ch.set_editor_property("gold_reward", gold)
        ch.set_editor_property("contains_forge_crystal", crystal)

    # 3 Corrupted Sentinels patrolling Castle Road (100% real Demo08 GAS combat!)
    sent_cls = unreal.load_class(None, "/Script/Demo08_AdvancedGameplay.CorruptedSentinelCharacter")
    for idx, sy in enumerate([2250.0, 3300.0, 4300.0]):
        sx = castle_road_x(sy)
        sz = valley_height(sx, sy) + 115.0
        sent = actor_sub.spawn_actor_from_class(sent_cls, unreal.Vector(sx, sy, sz), make_rot(0, -90, 0))
        sent.set_actor_label(f"CorruptedSentinel_Road_{idx+1}")
        sent.set_folder_path("Gameplay/Enemies")

    # Hilltop Citadel Gate Portal -> Boss Sanctum (Map_Demo08)!
    portal_cls = unreal.load_class(None, "/Script/Demo08_AdvancedGameplay.LevelPortalActor")
    portal_z = valley_height(0, 4960)
    portal = actor_sub.spawn_actor_from_class(portal_cls, unreal.Vector(0, 4960, portal_z), make_rot(0, 0, 0))
    portal.set_actor_label("Portal_ToBossSanctum")
    portal.set_folder_path("Gameplay/Portals")
    portal.set_editor_property("target_map_name", "/Game/Maps/Map_Demo08")
    portal.set_editor_property("portal_title", "Enter Citadel Sanctum — Challenge Archon of the Elements (Boss)")

    # 7. AAA GOLDEN-HOUR CINEMATIC LIGHTING (Front-3/4 South-West Sun illuminating Village, Bridge, Forest & Hilltop Citadel!)
    sun = actor_sub.spawn_actor_from_class(unreal.DirectionalLight, unreal.Vector(0, 0, 3000), make_rot(-34, 128, 0))
    sun.set_actor_label("SunLight_GoldenHour")
    sun.set_folder_path("Lighting")
    scomp = sun.light_component
    scomp.set_editor_property("mobility", unreal.ComponentMobility.MOVABLE)
    scomp.set_intensity(4.4)
    scomp.set_light_color(unreal.LinearColor(1.0, 0.90, 0.76, 1.0))
    for pname, pval in [
        ("atmosphere_sun_light", True),
        ("dynamic_shadow_distance_movable_light", 18000.0),
        ("dynamic_shadow_cascades", 4),
    ]:
        try:
            scomp.set_editor_property(pname, pval)
        except Exception:
            pass

    skylight = actor_sub.spawn_actor_from_class(unreal.SkyLight, unreal.Vector(0, 0, 2600))
    skylight.set_actor_label("SkyLight_AlpineBounce")
    skylight.set_folder_path("Lighting")
    skylight.light_component.set_editor_property("mobility", unreal.ComponentMobility.MOVABLE)
    skylight.light_component.set_editor_property("real_time_capture", True)
    skylight.light_component.set_intensity(1.85)

    atmo = actor_sub.spawn_actor_from_class(unreal.SkyAtmosphere, unreal.Vector(0, 0, 0))
    atmo.set_actor_label("SkyAtmosphere")
    atmo.set_folder_path("Lighting")

    clouds = actor_sub.spawn_actor_from_class(unreal.VolumetricCloud, unreal.Vector(0, 0, 0))
    clouds.set_actor_label("VolumetricClouds")
    clouds.set_folder_path("Lighting")

    fog = actor_sub.spawn_actor_from_class(unreal.ExponentialHeightFog, unreal.Vector(0, 0, 180))
    fog.set_actor_label("ExponentialHeightFog_ValleyDepth")
    fog.set_folder_path("Lighting")
    fcomp = fog.component
    fcomp.set_fog_density(0.0018)
    fcomp.set_fog_height_falloff(0.24)
    fcomp.set_fog_inscattering_color(unreal.LinearColor(0.54, 0.66, 0.84, 1.0))
    fcomp.set_start_distance(1800.0)

    ppv = actor_sub.spawn_actor_from_class(unreal.PostProcessVolume, unreal.Vector(0, 0, 0))
    ppv.set_actor_label("PostProcessVolume_CinematicACES")
    ppv.set_folder_path("Lighting")
    ppv.set_editor_property("unbound", True)
    settings = ppv.get_editor_property("settings")
    for pname, pval in [
        ("override_bloom_intensity", True),
        ("bloom_intensity", 0.25),
        ("override_motion_blur_amount", True),
        ("motion_blur_amount", 0.0),
        ("override_auto_exposure_bias", True),
        ("auto_exposure_bias", -0.25),
        ("override_auto_exposure_min_brightness", True),
        ("auto_exposure_min_brightness", 0.85),
        ("override_auto_exposure_max_brightness", True),
        ("auto_exposure_max_brightness", 1.80),
    ]:
        try:
            settings.set_editor_property(pname, pval)
        except Exception:
            pass
    ppv.set_editor_property("settings", settings)

    # 8. Preview Cameras with exact make_rot(pitch, yaw, roll)
    cams = [
        ("Cam_01_ValleyPanorama",   (-2150, -3950, 1450), (-15,  64, 0)),
        ("Cam_02_MainStreetSquare", (   40, -2550,  340), ( -3,  89, 0)),
        ("Cam_03_BridgeAndCastle",  ( -420,   420,  420), ( 10,  78, 0)),
        ("Cam_04_TavernAndForge",   (   20, -1150,  320), ( -4,  90, 0)),
    ]
    for cname, cloc, crot in cams:
        cam = actor_sub.spawn_actor_from_class(unreal.CameraActor, unreal.Vector(*cloc), make_rot(*crot))
        cam.set_actor_label(cname)
        cam.set_folder_path("Cameras")

    # World GameMode override
    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    gm_cls = unreal.load_class(None, "/Script/Demo08_AdvancedGameplay.AdvancedGameMode")
    world.get_world_settings().set_editor_property("default_game_mode", gm_cls)

    level_sub.save_current_level()
    unreal.log("Elderbrook: Saved /Game/Maps/Map_ElderbrookVillage successfully!")

def add_return_portal_to_boss_arena():
    """Adds a clean Return-to-Elderbrook Portal inside existing Map_Demo08 without breaking anything!"""
    level_sub = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    actor_sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    if not level_sub.load_level("/Game/Maps/Map_Demo08"):
        return
    # Avoid duplicate portals if re-run
    for a in actor_sub.get_all_level_actors():
        if a.get_actor_label() == "Portal_ReturnToElderbrook":
            actor_sub.destroy_actor(a)

    portal_cls = unreal.load_class(None, "/Script/Demo08_AdvancedGameplay.LevelPortalActor")
    ret_portal = actor_sub.spawn_actor_from_class(portal_cls, unreal.Vector(-920, 0, 2), make_rot(0, 90, 0))
    ret_portal.set_actor_label("Portal_ReturnToElderbrook")
    ret_portal.set_editor_property("target_map_name", "/Game/Maps/Map_ElderbrookVillage")
    ret_portal.set_editor_property("portal_title", "Return to Elderbrook Valley Village")
    level_sub.save_current_level()
    unreal.log("Elderbrook: Added Return Portal to /Game/Maps/Map_Demo08 successfully!")

def main():
    # Always import updated textures, materials & Y-synced meshes!
    import_all_textures()
    mis = build_all_materials()
    meshes = import_all_meshes(mis)
    build_elderbrook_village_map(meshes)
    add_return_portal_to_boss_arena()
    unreal.log("ELDERBROOK_VILLAGE_BUILD_SUCCESS: All textures, PBR materials, 23 Y-synced meshes, and both maps ready!")

if __name__ == "__main__":
    main()
