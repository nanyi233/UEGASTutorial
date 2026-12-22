"""
AAA Procedural PBR Texture & High-Detail Medieval Fantasy 3D Asset Generator
Generates:
  1. 14 Seamless 1024x1024 PBR Texture Suites (BaseColor, Normal, Roughness)
  2. 20+ Multi-Material UV-Mapped High-Detail Architectural, Terrain, Nature & Prop OBJ Meshes
Outputs to: Demo08_AdvancedGameplay/RawAssets/{Textures,Meshes}
All coordinates use Unreal Engine scale (1 unit = 1 cm, Z-up; OBJ exporter converts cleanly for UE5 import).
"""

import os
import math
import numpy as np
from PIL import Image, ImageDraw, ImageFilter
from scipy.ndimage import gaussian_filter, sobel

SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
PROJECT_DIR = os.path.dirname(SCRIPT_DIR)
TEX_DIR = os.path.join(PROJECT_DIR, "RawAssets", "Textures")
MESH_DIR = os.path.join(PROJECT_DIR, "RawAssets", "Meshes")
os.makedirs(TEX_DIR, exist_ok=True)
os.makedirs(MESH_DIR, exist_ok=True)

# ==============================================================================
# PART 1: PROCEDURAL SEAMLESS NOISE & 1024x1024 PBR TEXTURE SUITE GENERATOR
# ==============================================================================

def tileable_noise(size, freq, seed=0):
    rng = np.random.default_rng(seed)
    grid = rng.random((freq, freq), dtype=np.float32)
    # Periodic upsampling via FFT / bilinear tile
    y = np.linspace(0, freq, size, endpoint=False)
    x = np.linspace(0, freq, size, endpoint=False)
    xi = np.floor(x).astype(int) % freq
    yi = np.floor(y).astype(int) % freq
    xf = x - np.floor(x)
    yf = y - np.floor(y)
    # Smoothstep
    u = xf * xf * (3.0 - 2.0 * xf)
    v = yf * yf * (3.0 - 2.0 * yf)
    xi1 = (xi + 1) % freq
    yi1 = (yi + 1) % freq
    c00 = grid[np.ix_(yi, xi)]
    c10 = grid[np.ix_(yi, xi1)]
    c01 = grid[np.ix_(yi1, xi)]
    c11 = grid[np.ix_(yi1, xi1)]
    c0 = c00 * (1.0 - u[None, :]) + c10 * u[None, :]
    c1 = c01 * (1.0 - u[None, :]) + c11 * u[None, :]
    return c0 * (1.0 - v[:, None]) + c1 * v[:, None]

def tileable_fbm(size, base_freq=8, octaves=5, seed=0):
    acc = np.zeros((size, size), dtype=np.float32)
    amp = 0.5
    norm = 0.0
    for o in range(octaves):
        acc += amp * tileable_noise(size, base_freq * (2 ** o), seed + o * 31)
        norm += amp
        amp *= 0.5
    return acc / norm

def height_to_normal(height, strength=3.5):
    # Periodic sobel approximation
    h = height.astype(np.float32)
    gx = (np.roll(h, -1, axis=1) - np.roll(h, 1, axis=1)) * strength
    gy = (np.roll(h, -1, axis=0) - np.roll(h, 1, axis=0)) * strength
    gz = np.ones_like(h)
    length = np.sqrt(gx * gx + gy * gy + gz * gz) + 1e-6
    nx = (-gx / length) * 0.5 + 0.5
    ny = (-gy / length) * 0.5 + 0.5
    nz = (gz / length) * 0.5 + 0.5
    rgb = np.stack([nx, ny, nz], axis=-1)
    return np.clip(rgb * 255.0, 0, 255).astype(np.uint8)

def save_pbr_suite(name, base_rgb, height_map, roughness_map, normal_strength=4.0):
    img_b = Image.fromarray(np.clip(base_rgb, 0, 255).astype(np.uint8), "RGB")
    img_b.save(os.path.join(TEX_DIR, f"T_{name}_D.png"))
    img_n = Image.fromarray(height_to_normal(height_map, normal_strength), "RGB")
    img_n.save(os.path.join(TEX_DIR, f"T_{name}_N.png"))
    r8 = np.clip(roughness_map * 255.0, 0, 255).astype(np.uint8)
    img_r = Image.fromarray(np.stack([r8, r8, r8], axis=-1), "RGB")
    img_r.save(os.path.join(TEX_DIR, f"T_{name}_R.png"))

def generate_stone_masonry(name, size, rows, cols, base_col, var_col, mortar_col, moss_amt, seed, strength=5.0):
    rng = np.random.default_rng(seed)
    n1 = tileable_fbm(size, 8, 5, seed)
    n2 = tileable_fbm(size, 24, 4, seed + 100)
    y_idx = np.arange(size)[:, None]
    x_idx = np.arange(size)[None, :]
    row_h = size / rows
    col_w = size / cols

    r_id = np.floor(y_idx / row_h).astype(int)
    shift = (r_id % 2) * (col_w * 0.5)
    c_id = np.floor(((x_idx + shift) % size) / col_w).astype(int)

    ry = (y_idx % row_h) / row_h
    rx = (((x_idx + shift) % size) % col_w) / col_w
    # Organic edge perturbation
    edge_warp = (n2 - 0.5) * 0.08
    dy = np.minimum(ry, 1.0 - ry) + edge_warp
    dx = np.minimum(rx, 1.0 - rx) + edge_warp
    mortar_mask = np.clip(np.minimum(dx * cols / rows * 1.4, dy) * 14.0, 0.0, 1.0)
    # Per-block tone variation
    block_hash = ((r_id * 73856093) ^ (c_id * 19349663) ^ (seed * 83492791)) & 0xFFFF
    block_rand = (block_hash % 1000) / 1000.0

    height = mortar_mask * (0.55 + 0.25 * n1 + 0.15 * n2 + 0.1 * block_rand)
    height = gaussian_filter(height, sigma=1.1, mode='wrap')

    rgb = np.zeros((size, size, 3), dtype=np.float32)
    for ch in range(3):
        stone = base_col[ch] + (block_rand - 0.5) * var_col[ch] + (n1 - 0.5) * 32.0 + (n2 - 0.5) * 18.0
        rgb[:, :, ch] = mortar_col[ch] * (1.0 - mortar_mask) + stone * mortar_mask

    # Subtle moss in mortar crevices
    if moss_amt > 0:
        moss = np.clip((1.0 - mortar_mask) * n1 * moss_amt * 2.2, 0.0, 0.75)
        moss_col = np.array([58.0, 88.0, 42.0])
        for ch in range(3):
            rgb[:, :, ch] = rgb[:, :, ch] * (1.0 - moss) + moss_col[ch] * moss

    rough = 0.88 - 0.18 * mortar_mask + (n2 - 0.5) * 0.14
    save_pbr_suite(name, rgb, height, np.clip(rough, 0.35, 0.98), strength)

def generate_all_textures():
    S = 512  # Crisp 512x512 tiled PBR textures (fast import + small footprint + sharp tiling!)
    print("Generating 14 AAA PBR texture suites (BaseColor + Normal + Roughness)...")

    # 1. Cobblestone road
    generate_stone_masonry("Cobblestone", S, 10, 10, (124, 118, 110), (42, 38, 34), (48, 46, 40), 0.35, 11, 5.5)
    # 2. Medieval Ashlar Stone (village house foundation / bridge)
    generate_stone_masonry("MedievalStone", S, 8, 5, (142, 134, 122), (38, 34, 30), (58, 54, 48), 0.22, 22, 5.0)
    # 3. Castle Fortress Stone
    generate_stone_masonry("CastleStone", S, 10, 6, (108, 106, 104), (30, 30, 28), (44, 43, 42), 0.18, 33, 5.5)

    # 4. Half-Timbered Wattle & Daub Plaster with Dark Oak Timber Framing
    n_p = tileable_fbm(S, 10, 5, 44)
    n_g = tileable_fbm(S, 32, 4, 45)
    plaster = np.zeros((S, S, 3), dtype=np.float32)
    plaster[:, :, 0] = 212 + (n_p - 0.5) * 28
    plaster[:, :, 1] = 198 + (n_p - 0.5) * 26
    plaster[:, :, 2] = 172 + (n_p - 0.5) * 24
    # Vertical + Horizontal + Diagonal dark oak beams
    y, x = np.mgrid[0:S, 0:S]
    beam = (
        (y < 32) | (y > S - 32) | (np.abs(y - S // 2) < 18) |
        (x < 30) | (x > S - 30) | (np.abs(x - S // 2) < 18) |
        ((y < S // 2) & (np.abs((x % (S // 2)) - y * 0.9) < 14))
    ).astype(np.float32)
    beam = gaussian_filter(beam, sigma=1.0, mode='wrap')
    wood_grain = tileable_fbm(S, 6, 4, 46) * 0.5 + tileable_noise(S, 64, 47) * 0.5
    oak = np.stack([
        62 + (wood_grain - 0.5) * 26,
        42 + (wood_grain - 0.5) * 18,
        26 + (wood_grain - 0.5) * 12
    ], axis=-1)
    tp_rgb = plaster * (1.0 - beam[:, :, None]) + oak * beam[:, :, None]
    tp_h = 0.35 * (1.0 - beam) + 0.12 * n_p + beam * (0.78 + 0.12 * wood_grain)
    tp_r = 0.86 * (1.0 - beam) + 0.72 * beam + (n_g - 0.5) * 0.1
    save_pbr_suite("TimberPlaster", tp_rgb, tp_h, np.clip(tp_r, 0.4, 0.96), 4.8)

    # 5. Clay / Slate Roof Shingles
    n_rf = tileable_fbm(S, 12, 4, 55)
    rows_r, cols_r = 14, 12
    ry = (y % (S / rows_r)) / (S / rows_r)
    rid = np.floor(y / (S / rows_r)).astype(int)
    rx = (((x + (rid % 2) * (S / cols_r * 0.5)) % S) % (S / cols_r)) / (S / cols_r)
    cid = np.floor(((x + (rid % 2) * (S / cols_r * 0.5)) % S) / (S / cols_r)).astype(int)
    thash = (((rid * 92821) ^ (cid * 48611)) & 0xFF) / 255.0
    gap = np.clip(np.minimum(rx, 1.0 - rx) * 18.0, 0.0, 1.0)
    shingle_h = (0.25 + 0.75 * ry) * gap + 0.12 * n_rf
    rf_rgb = np.stack([
        132 + (thash - 0.5) * 34 + (n_rf - 0.5) * 26 - (1.0 - ry) * 28,
        62 + (thash - 0.5) * 22 + (n_rf - 0.5) * 20 - (1.0 - ry) * 18,
        46 + (thash - 0.5) * 18 + (n_rf - 0.5) * 16 - (1.0 - ry) * 14
    ], axis=-1) * (0.45 + 0.55 * gap[:, :, None])
    save_pbr_suite("RoofShingles", rf_rgb, shingle_h, np.clip(0.76 + (n_rf - 0.5) * 0.18, 0.45, 0.95), 5.2)

    # 6. Castle Slate Roof (deep medieval blue-slate)
    slate_rgb = np.stack([
        58 + (thash - 0.5) * 20 + (n_rf - 0.5) * 18 - (1.0 - ry) * 16,
        68 + (thash - 0.5) * 22 + (n_rf - 0.5) * 18 - (1.0 - ry) * 16,
        84 + (thash - 0.5) * 24 + (n_rf - 0.5) * 20 - (1.0 - ry) * 16
    ], axis=-1) * (0.5 + 0.5 * gap[:, :, None])
    save_pbr_suite("CastleSlate", slate_rgb, shingle_h, np.clip(0.62 + (n_rf - 0.5) * 0.16, 0.35, 0.9), 4.8)

    # 7. Dark Oak Wood Planks
    plank_rows = 8
    py = (y % (S / plank_rows)) / (S / plank_rows)
    pid = np.floor(y / (S / plank_rows)).astype(int)
    pvar = (((pid * 31337) & 0xFF) / 255.0 - 0.5) * 26
    grain = np.sin(y * 0.55 + tileable_fbm(S, 6, 4, 66) * 14.0) * 0.5 + 0.5
    seam = np.clip(np.minimum(py, 1.0 - py) * 24.0, 0.0, 1.0)
    wood_rgb = np.stack([
        86 + pvar + (grain - 0.5) * 24,
        58 + pvar * 0.7 + (grain - 0.5) * 16,
        36 + pvar * 0.5 + (grain - 0.5) * 12
    ], axis=-1) * (0.35 + 0.65 * seam[:, :, None])
    save_pbr_suite("DarkOakWood", wood_rgb, seam * (0.5 + 0.4 * grain), np.clip(0.74 - 0.14 * grain, 0.45, 0.94), 4.2)

    # 8. Lush Valley Grass
    g1 = tileable_fbm(S, 8, 5, 77)
    g2 = tileable_fbm(S, 32, 4, 78)
    blades = tileable_noise(S, 96, 79)
    grass_rgb = np.stack([
        58 + g1 * 48 + (blades - 0.5) * 26,
        96 + g1 * 56 + (g2 - 0.5) * 32 + (blades - 0.5) * 28,
        36 + g1 * 24 + (blades - 0.5) * 16
    ], axis=-1)
    save_pbr_suite("ValleyGrass", grass_rgb, 0.4 * g1 + 0.3 * g2 + 0.3 * blades, np.clip(0.84 + (g2 - 0.5) * 0.15, 0.65, 0.98), 3.6)

    # 9. Compacted Dirt Road
    d1 = tileable_fbm(S, 8, 5, 88)
    d2 = tileable_fbm(S, 32, 4, 89)
    dirt_rgb = np.stack([
        118 + (d1 - 0.5) * 40 + (d2 - 0.5) * 24,
        96 + (d1 - 0.5) * 34 + (d2 - 0.5) * 20,
        70 + (d1 - 0.5) * 26 + (d2 - 0.5) * 16
    ], axis=-1)
    save_pbr_suite("DirtRoad", dirt_rgb, 0.6 * d1 + 0.4 * d2, np.clip(0.88 + (d2 - 0.5) * 0.14, 0.68, 0.98), 4.0)

    # 10. Alpine Mountain Rock
    m1 = tileable_fbm(S, 6, 5, 99)
    m2 = tileable_fbm(S, 24, 4, 100)
    strata = np.sin(y * 0.08 + m1 * 8.0) * 0.5 + 0.5
    rock_rgb = np.stack([
        96 + (m1 - 0.5) * 38 + (strata - 0.5) * 22,
        94 + (m1 - 0.5) * 36 + (strata - 0.5) * 20,
        90 + (m1 - 0.5) * 34 + (strata - 0.5) * 18
    ], axis=-1)
    save_pbr_suite("MountainRock", rock_rgb, 0.45 * m1 + 0.3 * m2 + 0.25 * strata, np.clip(0.82 + (m2 - 0.5) * 0.18, 0.55, 0.98), 6.0)

    # 11. Tree Bark
    b1 = tileable_fbm(S, 8, 5, 111)
    furrow = np.sin(x * 0.35 + b1 * 9.0) * 0.5 + 0.5
    bark_rgb = np.stack([
        72 + (furrow - 0.5) * 28 + (b1 - 0.5) * 18,
        54 + (furrow - 0.5) * 20 + (b1 - 0.5) * 14,
        38 + (furrow - 0.5) * 14 + (b1 - 0.5) * 10
    ], axis=-1)
    save_pbr_suite("TreeBark", bark_rgb, 0.6 * furrow + 0.4 * b1, np.clip(0.88 + (b1 - 0.5) * 0.12, 0.7, 0.98), 5.5)

    # 12. Foliage (Deep Alpine Pine & Oak Greens)
    f1 = tileable_fbm(S, 12, 5, 122)
    f2 = tileable_noise(S, 64, 123)
    fol_rgb = np.stack([
        34 + f1 * 38 + f2 * 18,
        74 + f1 * 56 + f2 * 26,
        32 + f1 * 24 + f2 * 12
    ], axis=-1)
    save_pbr_suite("FoliageLeaf", fol_rgb, 0.5 * f1 + 0.5 * f2, np.clip(0.72 + (f2 - 0.5) * 0.18, 0.5, 0.94), 4.0)

    # 13. Market Awning Cloth (Crimson & Cream medieval stripes)
    c1 = tileable_fbm(S, 16, 4, 133)
    stripe = ((x // 64) % 2).astype(np.float32)
    cloth_rgb = np.stack([
        168 * stripe + 216 * (1.0 - stripe) + (c1 - 0.5) * 24,
        38 * stripe + 196 * (1.0 - stripe) + (c1 - 0.5) * 20,
        34 * stripe + 154 * (1.0 - stripe) + (c1 - 0.5) * 18
    ], axis=-1)
    save_pbr_suite("MarketCloth", cloth_rgb, 0.5 + 0.3 * c1 + 0.1 * np.sin(x * 0.05), np.clip(0.85 + (c1 - 0.5) * 0.1, 0.7, 0.96), 2.5)

    # 14. River Water Normal & Tint
    w1 = tileable_fbm(S, 10, 5, 144)
    w2 = tileable_fbm(S, 28, 4, 145)
    water_rgb = np.stack([
        34 + w1 * 28,
        92 + w1 * 42 + w2 * 18,
        118 + w1 * 48 + w2 * 24
    ], axis=-1)
    save_pbr_suite("RiverWater", water_rgb, 0.55 * w1 + 0.45 * w2, np.full((S, S), 0.08, dtype=np.float32), 2.8)

    # 15. Warm Mullioned Leaded-Glass Window Emissive Texture
    win = np.zeros((S, S, 3), dtype=np.float32)
    glow = tileable_fbm(S, 6, 4, 155)
    win[:, :, 0] = 255
    win[:, :, 1] = 198 + (glow - 0.5) * 40
    win[:, :, 2] = 98 + (glow - 0.5) * 35
    # Diamond/grid lead mullions + dark oak outer frame
    mullion = (
        (x < 28) | (x > S - 28) | (y < 28) | (y > S - 28) |
        (np.abs(x - S // 2) < 12) | (np.abs(y - S // 2) < 12) |
        (np.abs((x % 128) - 64) < 5) | (np.abs((y % 128) - 64) < 5)
    ).astype(np.float32)
    win_rgb = win * (1.0 - mullion[:, :, None]) + np.array([34, 24, 18])[None, None, :] * mullion[:, :, None]
    save_pbr_suite("WarmWindow", win_rgb, mullion * 0.8, 0.18 * (1.0 - mullion) + 0.8 * mullion, 3.5)

    # 16. Alpine Mountain Snow (for dramatic snow-capped valley peaks!)
    sn1 = tileable_fbm(S, 8, 5, 166)
    sn2 = tileable_noise(S, 48, 167)
    snow_rgb = np.stack([
        228 + (sn1 - 0.5) * 24 + (sn2 - 0.5) * 10,
        234 + (sn1 - 0.5) * 22 + (sn2 - 0.5) * 10,
        244 + (sn1 - 0.5) * 18 + (sn2 - 0.5) * 10
    ], axis=-1)
    save_pbr_suite("MountainSnow", snow_rgb, 0.7 * sn1 + 0.3 * sn2, np.clip(0.55 + (sn2 - 0.5) * 0.2, 0.35, 0.85), 2.8)

    print(f"Saved 16 PBR texture suites to {TEX_DIR}")

# ==============================================================================
# PART 2: PROCEDURAL MULTI-MATERIAL 3D MESH BUILDER (OBJ WITH CLEAN UVs)
# ==============================================================================

class ObjBuilder:
    def __init__(self, name):
        self.name = name
        self.verts = []
        self.uvs = []
        self.groups = {}  # mat_name -> list of ( (v0,uv0), (v1,uv1), (v2,uv2) )

    def add_v(self, x, y, z):
        self.verts.append((float(x), float(y), float(z)))
        return len(self.verts)

    def add_uv(self, u, v):
        self.uvs.append((float(u), float(v)))
        return len(self.uvs)

    def add_tri(self, mat, v0, uv0, v1, uv1, v2, uv2):
        self.groups.setdefault(mat, []).append(((v0, uv0), (v1, uv1), (v2, uv2)))

    def add_quad(self, mat, p0, p1, p2, p3, uv_scale=200.0, uv_override=None):
        # Computes planar local UV from quad dimensions automatically
        v0 = self.add_v(*p0); v1 = self.add_v(*p1); v2 = self.add_v(*p2); v3 = self.add_v(*p3)
        if uv_override:
            u0 = self.add_uv(*uv_override[0]); u1 = self.add_uv(*uv_override[1])
            u2 = self.add_uv(*uv_override[2]); u3 = self.add_uv(*uv_override[3])
        else:
            e1 = np.array(p1) - np.array(p0)
            e2 = np.array(p3) - np.array(p0)
            w = float(np.linalg.norm(e1)) / uv_scale
            h = float(np.linalg.norm(e2)) / uv_scale
            u0 = self.add_uv(0, 0); u1 = self.add_uv(w, 0); u2 = self.add_uv(w, h); u3 = self.add_uv(0, h)
        self.add_tri(mat, v0, u0, v1, u1, v2, u2)
        self.add_tri(mat, v0, u0, v2, u2, v3, u3)

    def add_box(self, mat, cx, cy, cz, sx, sy, sz, yaw=0.0, uv_scale=200.0):
        hx, hy, hz = sx * 0.5, sy * 0.5, sz * 0.5
        c, s = math.cos(yaw), math.sin(yaw)
        def tf(lx, ly, lz):
            return (cx + lx * c - ly * s, cy + lx * s + ly * c, cz + lz)
        p = [
            tf(-hx, -hy, -hz), tf( hx, -hy, -hz), tf( hx,  hy, -hz), tf(-hx,  hy, -hz),
            tf(-hx, -hy,  hz), tf( hx, -hy,  hz), tf( hx,  hy,  hz), tf(-hx,  hy,  hz),
        ]
        # 6 outward faces
        self.add_quad(mat, p[0], p[1], p[5], p[4], uv_scale)  # -Y
        self.add_quad(mat, p[1], p[2], p[6], p[5], uv_scale)  # +X
        self.add_quad(mat, p[2], p[3], p[7], p[6], uv_scale)  # +Y
        self.add_quad(mat, p[3], p[0], p[4], p[7], uv_scale)  # -X
        self.add_quad(mat, p[4], p[5], p[6], p[7], uv_scale)  # +Z
        self.add_quad(mat, p[3], p[2], p[1], p[0], uv_scale)  # -Z

    def add_cylinder(self, mat, cx, cy, z0, z1, r0, r1, segs=12, uv_scale=180.0, cap_top=True, cap_bot=False, wobble=0.0, seed=0):
        rng = np.random.default_rng(seed)
        ring0, ring1 = [], []
        for i in range(segs):
            ang = 2.0 * math.pi * i / segs
            w0 = 1.0 + (rng.uniform(-wobble, wobble) if wobble > 0 else 0.0)
            w1 = 1.0 + (rng.uniform(-wobble, wobble) if wobble > 0 else 0.0)
            ring0.append((cx + math.cos(ang) * r0 * w0, cy + math.sin(ang) * r0 * w0, z0))
            ring1.append((cx + math.cos(ang) * r1 * w1, cy + math.sin(ang) * r1 * w1, z1))
        for i in range(segs):
            j = (i + 1) % segs
            self.add_quad(mat, ring0[i], ring0[j], ring1[j], ring1[i], uv_scale)
        if cap_top and r1 > 1.0:
            vc = self.add_v(cx, cy, z1); uc = self.add_uv(0.5, 0.5)
            for i in range(segs):
                j = (i + 1) % segs
                vi = self.add_v(*ring1[i]); vj = self.add_v(*ring1[j])
                ui = self.add_uv(0.5 + 0.5 * math.cos(2 * math.pi * i / segs), 0.5 + 0.5 * math.sin(2 * math.pi * i / segs))
                uj = self.add_uv(0.5 + 0.5 * math.cos(2 * math.pi * j / segs), 0.5 + 0.5 * math.sin(2 * math.pi * j / segs))
                self.add_tri(mat, vc, uc, vi, ui, vj, uj)
        if cap_bot and r0 > 1.0:
            vc = self.add_v(cx, cy, z0); uc = self.add_uv(0.5, 0.5)
            for i in range(segs):
                j = (i + 1) % segs
                vi = self.add_v(*ring0[i]); vj = self.add_v(*ring0[j])
                ui = self.add_uv(0.5, 0.5); uj = self.add_uv(0.5, 0.5)
                self.add_tri(mat, vc, uc, vj, uj, vi, ui)

    def add_cone(self, mat, cx, cy, z0, z1, r0, segs=12, uv_scale=180.0, irreg=0.0, seed=0):
        rng = np.random.default_rng(seed)
        ring = []
        for i in range(segs):
            ang = 2.0 * math.pi * i / segs
            rr = r0 * (1.0 + (rng.uniform(-irreg, irreg) if irreg > 0 else 0.0))
            dz = rng.uniform(-irreg * 25.0, irreg * 25.0) if irreg > 0 else 0.0
            ring.append((cx + math.cos(ang) * rr, cy + math.sin(ang) * rr, z0 + dz))
        vtip = self.add_v(cx, cy, z1)
        utip = self.add_uv(0.5, 1.0)
        for i in range(segs):
            j = (i + 1) % segs
            vi = self.add_v(*ring[i]); vj = self.add_v(*ring[j])
            ui = self.add_uv(i / segs * 3.0, 0.0); uj = self.add_uv((i + 1) / segs * 3.0, 0.0)
            self.add_tri(mat, vi, ui, vj, uj, vtip, utip)

    def add_gable_roof(self, roof_mat, gable_mat, trim_mat, cx, cy, z_eave, w_x, l_y, ridge_h, overhang=48.0, thickness=18.0):
        # Gable runs along Y axis (ridge along Y, slopes along +-X)
        hx = w_x * 0.5 + overhang
        hy = l_y * 0.5 + overhang
        bx = w_x * 0.5
        by = l_y * 0.5
        z_top = z_eave + ridge_h

        # Left & Right pitched roof planes (top surface + underside)
        l0 = (cx - hx, cy - hy, z_eave - 22); l1 = (cx - hx, cy + hy, z_eave - 22)
        r0 = (cx + hx, cy - hy, z_eave - 22); r1 = (cx + hx, cy + hy, z_eave - 22)
        t0 = (cx, cy - hy, z_top);            t1 = (cx, cy + hy, z_top)

        self.add_quad(roof_mat, l0, l1, t1, t0, 180.0)
        self.add_quad(roof_mat, t0, t1, r1, r0, 180.0)
        # Underside soffit
        self.add_quad(trim_mat, t0, t1, (l1[0], l1[1], l1[2] - thickness), (l0[0], l0[1], l0[2] - thickness), 180.0)
        self.add_quad(trim_mat, (r0[0], r0[1], r0[2] - thickness), (r1[0], r1[1], r1[2] - thickness), t1, t0, 180.0)
        # Ridge beam
        self.add_box(trim_mat, cx, cy, z_top + 4, 24, l_y + overhang * 2.05, 22, uv_scale=150.0)

        # Front & Back triangular gable walls
        for sy_sign in (-1.0, 1.0):
            gy = cy + sy_sign * by
            p_l = (cx - bx, gy, z_eave); p_r = (cx + bx, gy, z_eave); p_t = (cx, gy, z_top - 6)
            vl = self.add_v(*p_l); vr = self.add_v(*p_r); vt = self.add_v(*p_t)
            ul = self.add_uv(0, 0); ur = self.add_uv(w_x / 200.0, 0); ut = self.add_uv(w_x / 400.0, ridge_h / 200.0)
            if sy_sign > 0:
                self.add_tri(gable_mat, vl, ul, vt, ut, vr, ur)
            else:
                self.add_tri(gable_mat, vl, ul, vr, ur, vt, ut)
            # Bargeboard timber trim along gable roof edges
            fy = cy + sy_sign * (hy - 4)
            self.add_quad(trim_mat, (cx - hx, fy, z_eave - 34), (cx, fy, z_top - 12), (cx, fy, z_top + 10), (cx - hx, fy, z_eave - 14), 140.0)
            self.add_quad(trim_mat, (cx, fy, z_top - 12), (cx + hx, fy, z_eave - 34), (cx + hx, fy, z_eave - 14), (cx, fy, z_top + 10), 140.0)

    def add_window(self, frame_mat, glass_mat, cx, cy, cz, w, h, yaw=0.0):
        # Recessed wooden frame + warm glowing mullioned glass pane
        c, s = math.cos(yaw), math.sin(yaw)
        self.add_box(frame_mat, cx, cy, cz - h * 0.5 - 6, w + 24, 24, 14, yaw, 120.0)  # Sill
        self.add_box(frame_mat, cx, cy, cz + h * 0.5 + 6, w + 20, 18, 12, yaw, 120.0)  # Lintel
        self.add_box(frame_mat, cx - (w * 0.5 + 5) * c, cy - (w * 0.5 + 5) * s, cz, 12, 18, h + 12, yaw, 120.0)
        self.add_box(frame_mat, cx + (w * 0.5 + 5) * c, cy + (w * 0.5 + 5) * s, cz, 12, 18, h + 12, yaw, 120.0)
        # Glass quad slightly proud of wall
        off_n = 7.0
        nx, ny = -s * off_n, c * off_n
        p0 = (cx - w * 0.5 * c + nx, cy - w * 0.5 * s + ny, cz - h * 0.5)
        p1 = (cx + w * 0.5 * c + nx, cy + w * 0.5 * s + ny, cz - h * 0.5)
        p2 = (cx + w * 0.5 * c + nx, cy + w * 0.5 * s + ny, cz + h * 0.5)
        p3 = (cx - w * 0.5 * c + nx, cy - w * 0.5 * s + ny, cz + h * 0.5)
        self.add_quad(glass_mat, p0, p1, p2, p3, uv_override=[(0, 0), (1, 0), (1, 1), (0, 1)])
        # Reverse side just in case
        self.add_quad(glass_mat, p1, p0, p3, p2, uv_override=[(1, 0), (0, 0), (0, 1), (1, 1)])

    def add_door(self, frame_mat, wood_mat, cx, cy, z_base, w=118, h=215, yaw=0.0):
        c, s = math.cos(yaw), math.sin(yaw)
        cz = z_base + h * 0.5
        self.add_box(frame_mat, cx, cy, z_base + h + 8, w + 32, 26, 18, yaw, 120.0)
        self.add_box(frame_mat, cx - (w * 0.5 + 8) * c, cy - (w * 0.5 + 8) * s, cz, 16, 26, h, yaw, 120.0)
        self.add_box(frame_mat, cx + (w * 0.5 + 8) * c, cy + (w * 0.5 + 8) * s, cz, 16, 26, h, yaw, 120.0)
        self.add_box(wood_mat, cx, cy, cz, w, 16, h, yaw, 160.0)

    def save(self, filename):
        path = os.path.join(MESH_DIR, filename)
        with open(path, "w", encoding="utf-8") as f:
            f.write(f"# UEGASTutorial AAA Medieval Asset: {self.name}\n")
            f.write(f"o {self.name}\n")
            for x, y, z in self.verts:
                # UE5 OBJ importer negates Y (right-handed -> left-handed); pre-negate Y so UE5 coordinates match (x, y, z) 1:1!
                f.write(f"v {x:.2f} {-y:.2f} {z:.2f}\n")
            for u, v in self.uvs:
                f.write(f"vt {u:.4f} {v:.4f}\n")
            for mat, tris in self.groups.items():
                f.write(f"usemtl {mat}\n")
                for (v0, u0), (v1, u1), (v2, u2) in tris:
                    f.write(f"f {v0}/{u0} {v2}/{u2} {v1}/{u1}\n")
        return path

# ==============================================================================
# PART 3: SHARED VALLEY TERRAIN HEIGHTFIELD FUNCTION (EXACT MATCH FOR PLACEMENT)
# ==============================================================================

def river_center_y(x):
    """Winding Crystal River crossing the valley around Y = +1250"""
    return 1250.0 + 340.0 * math.sin(x * 0.00055) + 120.0 * math.cos(x * 0.0011)

def castle_road_x(y):
    """Winding Castle Road climbing north from bridge (0, 1450) to Castle Gate (0, 5600)"""
    if y < 1450.0:
        return 0.0
    t = min(max((y - 1450.0) / 4150.0, 0.0), 1.0)
    return 520.0 * math.sin(t * math.pi * 2.0) * (1.0 - 0.35 * t)

def valley_height(x, y):
    """
    Deterministic alpine valley heightfield (in cm):
      - Village core (|x| < 1800, y in [-3600, +1000]): gently terraced valley floor ~ 0 cm
      - Crystal River gorge along y = river_center_y(x): carved to -210 cm
      - Castle Hill & Plateau (centered at x=0, y=6400): rises smoothly to +1750 cm
      - Castle Road corridor: smoothly grades from 0 cm (bridge) -> +1750 cm (castle gate)
      - Surrounding Alpine Mountain Ring (r > 5200 cm): dramatic eroded peaks up to +7200 cm
    """
    # 1. Base subtle organic undulation
    undul = (
        28.0 * math.sin(x * 0.0007) * math.cos(y * 0.0007) +
        14.0 * math.sin(x * 0.0019 + y * 0.0013)
    )

    # Flatten village core gently
    vill_dist = math.hypot(x / 2200.0, (y + 1100.0) / 2600.0)
    vill_flat = max(0.0, min(1.0, (vill_dist - 0.65) / 0.55))
    z = undul * (0.2 + 0.8 * vill_flat)

    # 2. Hilltop Castle Plateau (centered at 0, 6400, radius ~1800 flat top)
    cd = math.hypot(x / 1.15, (y - 6400.0))
    if cd < 4800.0:
        t = max(0.0, min(1.0, (4800.0 - cd) / 3100.0))
        castle_h = 1750.0 * (t * t * (3.0 - 2.0 * t))
        z = max(z, castle_h)

    # 3. Smooth Castle Road ramp from bridge (Y=1500, Z=0) to Castle Gate (Y=5400, Z=1750)
    if 1450.0 <= y <= 5550.0:
        rx = castle_road_x(y)
        dx = abs(x - rx)
        if dx < 560.0:
            rt = max(0.0, min(1.0, (y - 1500.0) / 3850.0))
            road_z = 1750.0 * (rt * rt * (3.0 - 2.0 * rt))
            blend = 1.0 - max(0.0, min(1.0, (dx - 240.0) / 320.0))
            blend = blend * blend * (3.0 - 2.0 * blend)
            z = z * (1.0 - blend) + road_z * blend

    # 4. Surrounding Alpine Mountain Ring (protects southern vista + dramatic north/east/west peaks)
    # Center slightly north so valley feels nestled inside a horseshoe alpine basin
    rx_m = x / 6200.0
    ry_m = (y - 1400.0) / 7600.0
    mr = math.hypot(rx_m, ry_m)
    if mr > 0.82:
        mt = (mr - 0.82) / 1.05
        # Ridged alpine peaks
        ridge = (
            abs(math.sin(x * 0.00042 + y * 0.00031)) * 0.55 +
            abs(math.cos(x * 0.00089 - y * 0.00067)) * 0.30 +
            abs(math.sin(x * 0.0017 + y * 0.0019)) * 0.15
        )
        # Keep southern entry lower for cinematic valley opening
        south_damp = 0.45 if y < -3800.0 else 1.0
        m_h = (mt ** 1.55) * (3600.0 + 3400.0 * ridge) * south_damp
        z += m_h

    # 5. Carve Crystal River Gorge (smooth U-channel crossing valley)
    ry_c = river_center_y(x)
    rdist = abs(y - ry_c)
    if rdist < 620.0 and abs(x) < 9500.0:
        rt = 1.0 - (rdist / 620.0)
        rt = rt * rt * (3.0 - 2.0 * rt)
        # Riverbed stays at ~ -210 cm
        target_bed = -210.0
        z = z * (1.0 - rt) + min(z, target_bed) * rt

    return z

# ==============================================================================
# PART 4: BUILD ALL 20+ HIGH-DETAIL MEDIEVAL MESHES
# ==============================================================================

def build_valley_terrain():
    ob = ObjBuilder("SM_ValleyTerrain")
    N = 128
    half = 13500.0  # 270m x 270m alpine valley
    step = (half * 2.0) / N
    verts_grid = [[0] * (N + 1) for _ in range(N + 1)]
    uvs_grid = [[0] * (N + 1) for _ in range(N + 1)]
    heights = [[0.0] * (N + 1) for _ in range(N + 1)]

    for iy in range(N + 1):
        y = -half + iy * step
        for ix in range(N + 1):
            x = -half + ix * step
            z = valley_height(x, y)
            heights[iy][ix] = z
            verts_grid[iy][ix] = ob.add_v(x, y, z)
            uvs_grid[iy][ix] = ob.add_uv(x / 650.0, y / 650.0)

    for iy in range(N):
        for ix in range(N):
            z_avg = 0.25 * (heights[iy][ix] + heights[iy][ix + 1] + heights[iy + 1][ix] + heights[iy + 1][ix + 1])
            dz_x = abs(heights[iy][ix + 1] - heights[iy][ix]) / step
            dz_y = abs(heights[iy + 1][ix] - heights[iy][ix]) / step
            slope = max(dz_x, dz_y)
            cx = -half + (ix + 0.5) * step
            cy = -half + (iy + 0.5) * step

            # Assign material naturally by slope, elevation & river/road proximity!
            if abs(cy - river_center_y(cx)) < 420.0 and z_avg < -25.0:
                mat = "MI_DirtRoad"  # Wet pebble riverbed
            elif z_avg > 3350.0 and slope < 0.95:
                mat = "MI_MountainSnow"  # Snow-capped alpine summits!
            elif z_avg > 1950.0 or slope > 0.58:
                mat = "MI_MountainRock"
            elif (abs(cx) < 280.0 and -3300.0 <= cy <= 1050.0) or (math.hypot(cx, cy + 200.0) < 760.0):
                mat = "MI_Cobblestone"  # Main street + Central Village Square!
            elif 1450.0 <= cy <= 5550.0 and abs(cx - castle_road_x(cy)) < 255.0:
                mat = "MI_DirtRoad"  # Castle climb road
            else:
                mat = "MI_ValleyGrass"

            v00 = verts_grid[iy][ix];     u00 = uvs_grid[iy][ix]
            v10 = verts_grid[iy][ix + 1]; u10 = uvs_grid[iy][ix + 1]
            v11 = verts_grid[iy + 1][ix + 1]; u11 = uvs_grid[iy + 1][ix + 1]
            v01 = verts_grid[iy + 1][ix]; u01 = uvs_grid[iy + 1][ix]
            ob.add_tri(mat, v00, u00, v10, u10, v11, u11)
            ob.add_tri(mat, v00, u00, v11, u11, v01, u01)

    ob.save("SM_ValleyTerrain.obj")

def build_river_surface():
    ob = ObjBuilder("SM_RiverWater")
    segs = 90
    x_min, x_max = -9200.0, 9200.0
    width = 430.0
    water_z = -72.0
    prev_l = prev_r = None
    for i in range(segs + 1):
        t = i / segs
        x = x_min + (x_max - x_min) * t
        yc = river_center_y(x)
        pl = (x, yc - width, water_z)
        pr = (x, yc + width, water_z)
        if prev_l is not None:
            ob.add_quad("MI_RiverWater", prev_l, pl, pr, prev_r, uv_override=[
                ((i - 1) * 0.45, 0.0), (i * 0.45, 0.0), (i * 0.45, 1.5), ((i - 1) * 0.45, 1.5)
            ])
        prev_l, prev_r = pl, pr
    ob.save("SM_RiverWater.obj")

def build_cottage_small():
    ob = ObjBuilder("SM_Cottage_Small")
    # 1. Dressed stone foundation plinth (660 x 820 x 135 cm)
    ob.add_box("MI_MedievalStone", 0, 0, 50, 670, 830, 140, uv_scale=180.0)
    # 2. Half-timbered main body (640 x 800 x 310 cm)
    ob.add_box("MI_TimberPlaster", 0, 0, 275, 640, 800, 310, uv_scale=240.0)
    # 3. Exposed dark oak corner posts & mid-band timber beams
    for sx in (-322, 322):
        for sy in (-402, 402):
            ob.add_box("MI_DarkOakWood", sx, sy, 275, 24, 24, 320, uv_scale=150.0)
    ob.add_box("MI_DarkOakWood", 0, 0, 124, 668, 828, 18, uv_scale=160.0)
    ob.add_box("MI_DarkOakWood", 0, 0, 428, 668, 828, 22, uv_scale=160.0)
    # 4. Steep clay-shingle pitched gable roof with deep eaves
    ob.add_gable_roof("MI_RoofShingles", "MI_TimberPlaster", "MI_DarkOakWood", 0, 0, 435, 640, 800, 310, overhang=65.0)
    # 5. Tall stone chimney with cap
    ob.add_box("MI_MedievalStone", 210, -180, 520, 110, 110, 420, uv_scale=160.0)
    ob.add_box("MI_MedievalStone", 210, -180, 740, 134, 134, 28, uv_scale=160.0)
    # 6. Front oak door + timber awning porch + stone step
    ob.add_box("MI_MedievalStone", 0, -445, 16, 175, 95, 42, uv_scale=140.0)
    ob.add_door("MI_DarkOakWood", "MI_DarkOakWood", 0, -402, 35, 118, 215, 0.0)
    ob.add_box("MI_DarkOakWood", -88, -475, 145, 18, 18, 250)
    ob.add_box("MI_DarkOakWood", 88, -475, 145, 18, 18, 250)
    ob.add_box("MI_RoofShingles", 0, -455, 278, 220, 120, 20)
    # 7. Warm glowing mullioned windows on front, sides & gable
    ob.add_window("MI_DarkOakWood", "MI_WarmWindow", -195, -402, 265, 105, 115, 0.0)
    ob.add_window("MI_DarkOakWood", "MI_WarmWindow",  195, -402, 265, 105, 115, 0.0)
    ob.add_window("MI_DarkOakWood", "MI_WarmWindow",    0, -402, 545,  90,  95, 0.0)
    ob.add_window("MI_DarkOakWood", "MI_WarmWindow", -322, -120, 265, 105, 115, math.pi * 0.5)
    ob.add_window("MI_DarkOakWood", "MI_WarmWindow", -322,  160, 265, 105, 115, math.pi * 0.5)
    ob.add_window("MI_DarkOakWood", "MI_WarmWindow",  322,  120, 265, 105, 115, -math.pi * 0.5)
    ob.save("SM_Cottage_Small.obj")

def build_cottage_two_story():
    ob = ObjBuilder("SM_Cottage_TwoStory")
    # Ground floor stone + plaster
    ob.add_box("MI_MedievalStone", 0, 0, 130, 740, 920, 300, uv_scale=180.0)
    # Jetted overhanging second floor (classic medieval Tudor silhouette!)
    ob.add_box("MI_TimberPlaster", 0, 0, 430, 810, 980, 310, uv_scale=240.0)
    # Corbel brackets under overhang
    for sy in (-420, -210, 0, 210, 420):
        ob.add_box("MI_DarkOakWood", -385, sy, 265, 48, 22, 36)
        ob.add_box("MI_DarkOakWood",  385, sy, 265, 48, 22, 36)
    ob.add_box("MI_DarkOakWood", 0, 0, 282, 835, 1005, 22)
    ob.add_box("MI_DarkOakWood", 0, 0, 584, 835, 1005, 24)
    # Steep gable roof + side cross-gable wing
    ob.add_gable_roof("MI_RoofShingles", "MI_TimberPlaster", "MI_DarkOakWood", 0, 0, 592, 810, 980, 355, overhang=70.0)
    # Chimney
    ob.add_box("MI_MedievalStone", -260, 240, 680, 120, 120, 480, uv_scale=160.0)
    ob.add_box("MI_MedievalStone", -260, 240, 930, 146, 146, 30, uv_scale=160.0)
    # Door & glowing windows on both stories
    ob.add_door("MI_DarkOakWood", "MI_DarkOakWood", 0, -462, 10, 125, 225, 0.0)
    ob.add_box("MI_MedievalStone", 0, -505, 10, 180, 90, 36)
    for wx in (-220, 220):
        ob.add_window("MI_DarkOakWood", "MI_WarmWindow", wx, -462, 175, 105, 115, 0.0)
    for wx in (-240, 0, 240):
        ob.add_window("MI_DarkOakWood", "MI_WarmWindow", wx, -492, 430, 110, 125, 0.0)
    ob.add_window("MI_DarkOakWood", "MI_WarmWindow", 0, -492, 715, 95, 100, 0.0)
    for wy in (-240, 240):
        ob.add_window("MI_DarkOakWood", "MI_WarmWindow", -407, wy, 430, 110, 125, math.pi * 0.5)
        ob.add_window("MI_DarkOakWood", "MI_WarmWindow",  407, wy, 430, 110, 125, -math.pi * 0.5)
    ob.save("SM_Cottage_TwoStory.obj")

def build_tavern_golden_griffin():
    ob = ObjBuilder("SM_Tavern_GoldenGriffin")
    # Grand stone tavern ground floor (1180 x 1450 x 330 cm)
    ob.add_box("MI_MedievalStone", 0, 0, 150, 1180, 1450, 340, uv_scale=190.0)
    # Overhanging timber-framed grand upper story
    ob.add_box("MI_TimberPlaster", 0, 0, 480, 1260, 1530, 340, uv_scale=250.0)
    ob.add_box("MI_DarkOakWood", 0, 0, 318, 1295, 1565, 26)
    ob.add_box("MI_DarkOakWood", 0, 0, 648, 1295, 1565, 28)
    # Covered timber tavern colonnade porch along front (+X facing Village Square)
    ob.add_box("MI_MedievalStone", 700, 0, 18, 260, 1380, 44, uv_scale=170.0)
    for py in (-620, -310, 0, 310, 620):
        ob.add_box("MI_DarkOakWood", 805, py, 175, 28, 28, 290)
    ob.add_box("MI_DarkOakWood", 805, 0, 322, 34, 1320, 28)
    # Sloped porch roof
    ob.add_quad("MI_RoofShingles", (590, -680, 395), (845, -680, 318), (845, 680, 318), (590, 680, 395), 170.0)
    # Grand pitched main roof
    ob.add_gable_roof("MI_RoofShingles", "MI_TimberPlaster", "MI_DarkOakWood", 0, 0, 655, 1260, 1530, 440, overhang=85.0)
    # Twin chimneys
    for cy in (-440, 440):
        ob.add_box("MI_MedievalStone", -360, cy, 780, 140, 140, 560, uv_scale=170.0)
        ob.add_box("MI_MedievalStone", -360, cy, 1070, 168, 168, 34, uv_scale=170.0)
    # Hanging Golden Griffin Signboard
    ob.add_box("MI_DarkOakWood", 870, 260, 285, 140, 16, 16)
    ob.add_box("MI_MarketCloth", 905, 260, 225, 14, 98, 86)
    # Double Tavern Entrance Doors (+X face)
    ob.add_door("MI_DarkOakWood", "MI_DarkOakWood", 592, 0, 36, 190, 240, -math.pi * 0.5)
    # Warm inviting tavern windows on ground & second floors
    for wy in (-420, -210, 210, 420):
        ob.add_window("MI_DarkOakWood", "MI_WarmWindow", 592, wy, 195, 120, 130, -math.pi * 0.5)
    for wy in (-460, -155, 155, 460):
        ob.add_window("MI_DarkOakWood", "MI_WarmWindow", 632, wy, 485, 125, 140, -math.pi * 0.5)
        ob.add_window("MI_DarkOakWood", "MI_WarmWindow", -632, wy, 485, 125, 140, math.pi * 0.5)
    for wx in (-280, 0, 280):
        ob.add_window("MI_DarkOakWood", "MI_WarmWindow", wx, -767, 485, 125, 140, 0.0)
        ob.add_window("MI_DarkOakWood", "MI_WarmWindow", wx,  767, 485, 125, 140, math.pi)
    ob.save("SM_Tavern_GoldenGriffin.obj")

def build_blacksmith_forge():
    ob = ObjBuilder("SM_Blacksmith_Forge")
    # Cobble/stone workshop floor pad
    ob.add_box("MI_MedievalStone", 0, 0, 12, 960, 760, 36, uv_scale=160.0)
    # Back enclosed stone workshop wall & timber upper section
    ob.add_box("MI_MedievalStone", 220, 0, 195, 480, 720, 350, uv_scale=180.0)
    ob.add_gable_roof("MI_RoofShingles", "MI_TimberPlaster", "MI_DarkOakWood", 40, 0, 365, 920, 760, 285, overhang=60.0)
    # Open front smithy shed timber pillars
    for sy in (-340, 0, 340):
        ob.add_box("MI_DarkOakWood", -400, sy, 195, 34, 34, 345)
    ob.add_box("MI_DarkOakWood", -400, 0, 355, 36, 730, 28)
    # Massive Stone Forge Hearth & Tapered Chimney Stack
    ob.add_box("MI_CastleStone", -90, -210, 120, 220, 220, 220, uv_scale=150.0)
    ob.add_box("MI_CastleStone", -90, -210, 490, 150, 150, 540, uv_scale=150.0)
    ob.add_box("MI_CastleStone", -90, -210, 770, 182, 182, 32, uv_scale=150.0)
    # Glowing coal ember bed inside hearth!
    ob.add_box("MI_WarmWindow", -145, -210, 118, 120, 125, 48, uv_scale=100.0)
    # Oak stump + Iron Anvil in open smithy
    ob.add_cylinder("MI_TreeBark", -240, 45, 25, 108, 42, 38, segs=10)
    ob.add_box("MI_CastleStone", -240, 45, 122, 74, 34, 24)
    ob.add_box("MI_CastleStone", -240, 45, 142, 116, 44, 26)
    # Quenching barrel + workbench
    ob.add_cylinder("MI_DarkOakWood", -290, 195, 25, 115, 38, 42, segs=12)
    ob.add_box("MI_DarkOakWood", -85, 240, 95, 240, 90, 18)
    ob.add_window("MI_DarkOakWood", "MI_WarmWindow", -22, 180, 210, 100, 110, math.pi * 0.5)
    ob.save("SM_Blacksmith_Forge.obj")

def build_market_stall():
    ob = ObjBuilder("SM_MarketStall")
    # Timber corner posts
    for sx in (-165, 165):
        ob.add_box("MI_DarkOakWood", sx, -95, 125, 18, 18, 250)
        ob.add_box("MI_DarkOakWood", sx,  95, 145, 18, 18, 290)
    # Counter & side boards
    ob.add_box("MI_DarkOakWood", 0, -25, 55, 345, 120, 105)
    ob.add_box("MI_DarkOakWood", 0, -25, 112, 365, 145, 14)
    # Sloped striped medieval cloth awning
    ob.add_quad("MI_MarketCloth", (-195, -135, 232), (195, -135, 232), (195, 125, 296), (-195, 125, 296), uv_override=[(0, 0), (2, 0), (2, 1), (0, 1)])
    ob.add_quad("MI_MarketCloth", (195, -135, 228), (-195, -135, 228), (-195, 125, 292), (195, 125, 292), uv_override=[(2, 0), (0, 0), (0, 1), (2, 1)])
    # Front scalloped cloth valance
    ob.add_box("MI_MarketCloth", 0, -135, 215, 390, 8, 36)
    # Goods crates & barrel on/beside stall
    ob.add_box("MI_DarkOakWood", -85, -25, 142, 62, 54, 48)
    ob.add_box("MI_DarkOakWood",  65, -20, 138, 56, 52, 42)
    ob.add_cylinder("MI_DarkOakWood", 225, -35, 0, 92, 34, 38, segs=12)
    ob.save("SM_MarketStall.obj")

def build_stone_bridge():
    """Grand arched medieval stone bridge spanning Crystal River (Y from -480 to +480)"""
    ob = ObjBuilder("SM_StoneBridge")
    length = 1040.0
    width = 480.0
    segs = 24
    # Arched deck & masonry spandrel walls with graceful central arch opening
    for i in range(segs):
        t0 = i / segs
        t1 = (i + 1) / segs
        y0 = -length * 0.5 + t0 * length
        y1 = -length * 0.5 + t1 * length
        # Gentle camelback roadway arch (+85 cm at center)
        deck0 = 85.0 * math.sin(t0 * math.pi)
        deck1 = 85.0 * math.sin(t1 * math.pi)
        # Vaulted arch underside (leaves wide river passage in center!)
        arch0 = -240.0 + 275.0 * (math.sin(t0 * math.pi) ** 1.45)
        arch1 = -240.0 + 275.0 * (math.sin(t1 * math.pi) ** 1.45)
        arch0 = min(arch0, deck0 - 48.0)
        arch1 = min(arch1, deck1 - 48.0)

        hw = width * 0.5
        # Cobble deck surface
        ob.add_quad("MI_Cobblestone", (-hw, y0, deck0), (hw, y0, deck0), (hw, y1, deck1), (-hw, y1, deck1), 180.0)
        # Arch vault underside
        ob.add_quad("MI_MedievalStone", (hw, y0, arch0), (-hw, y0, arch0), (-hw, y1, arch1), (hw, y1, arch1), 180.0)
        # Left & Right masonry spandrel side walls
        ob.add_quad("MI_MedievalStone", (-hw, y0, arch0), (-hw, y1, arch1), (-hw, y1, deck1), (-hw, y0, deck0), 170.0)
        ob.add_quad("MI_MedievalStone", (hw, y1, arch1), (hw, y0, arch0), (hw, y0, deck0), (hw, y1, deck1), 170.0)
        # Stone parapets on both sides
        pw = 38.0; ph = 105.0
        for sgn in (-1.0, 1.0):
            x_out = sgn * hw
            x_in = sgn * (hw - pw)
            x_a, x_b = (x_out, x_in) if sgn < 0 else (x_in, x_out)
            ob.add_quad("MI_CastleStone", (x_a, y0, deck0 + ph), (x_b, y0, deck0 + ph), (x_b, y1, deck1 + ph), (x_a, y1, deck1 + ph), 140.0)
            ob.add_quad("MI_MedievalStone", (x_out, y0, deck0), (x_out, y1, deck1), (x_out, y1, deck1 + ph), (x_out, y0, deck0 + ph), 150.0)
            ob.add_quad("MI_MedievalStone", (x_in, y1, deck1), (x_in, y0, deck0), (x_in, y0, deck0 + ph), (x_in, y1, deck1 + ph), 150.0)

    # 4 corner stone bridge piers + 2 central cutwater piers
    for py in (-495, 0, 495):
        pz = 85.0 * math.sin(((py + length * 0.5) / length) * math.pi)
        for sx in (-255, 255):
            ob.add_box("MI_CastleStone", sx, py, (pz - 240.0) * 0.5 + 40.0, 90, 95, pz + 390.0, uv_scale=160.0)
            ob.add_box("MI_CastleStone", sx, py, pz + 160.0, 108, 112, 26, uv_scale=140.0)
    ob.save("SM_StoneBridge.obj")

def build_hilltop_castle():
    """Monumental AAA Hilltop Citadel overlooking Elderbrook Valley (32m x 32m footprint, 26m tall Keep!)"""
    ob = ObjBuilder("SM_HilltopCastle")
    # 1. Massive foundation terrace skirt (anchors cleanly into hilltop plateau!)
    ob.add_box("MI_CastleStone", 0, 0, -180, 3200, 3000, 420, uv_scale=280.0)
    # 2. Outer Crenellated Curtain Walls (North, East, West + South with Gatehouse opening)
    wall_h = 740.0
    ob.add_box("MI_CastleStone", 0, 1380, wall_h * 0.5, 2800, 170, wall_h, uv_scale=240.0)      # North
    ob.add_box("MI_CastleStone", -1380, 0, wall_h * 0.5, 170, 2760, wall_h, uv_scale=240.0)     # West
    ob.add_box("MI_CastleStone",  1380, 0, wall_h * 0.5, 170, 2760, wall_h, uv_scale=240.0)     # East
    # South wall split around grand Gatehouse
    ob.add_box("MI_CastleStone", -860, -1380, wall_h * 0.5, 1040, 170, wall_h, uv_scale=240.0)
    ob.add_box("MI_CastleStone",  860, -1380, wall_h * 0.5, 1040, 170, wall_h, uv_scale=240.0)

    # Crenellations (merlons) around curtain walls
    for mx in range(-1250, 1251, 210):
        ob.add_box("MI_CastleStone", mx, 1380, wall_h + 48, 105, 185, 96, uv_scale=160.0)
        if abs(mx) > 360:
            ob.add_box("MI_CastleStone", mx, -1380, wall_h + 48, 105, 185, 96, uv_scale=160.0)
    for my in range(-1200, 1201, 210):
        ob.add_box("MI_CastleStone", -1380, my, wall_h + 48, 185, 105, 96, uv_scale=160.0)
        ob.add_box("MI_CastleStone",  1380, my, wall_h + 48, 185, 105, 96, uv_scale=160.0)

    # 3. 4 Grand Corner Cylindrical Watchtowers with Conical Blue-Slate Spires
    for sx in (-1380, 1380):
        for sy in (-1380, 1380):
            ob.add_cylinder("MI_CastleStone", sx, sy, -80, 1180, 290, 265, segs=16, uv_scale=220.0)
            ob.add_cylinder("MI_CastleStone", sx, sy, 1160, 1260, 315, 315, segs=16, uv_scale=200.0)  # Machicolation ring
            ob.add_cone("MI_CastleSlate", sx, sy, 1245, 1840, 345, segs=16, uv_scale=200.0)

    # 4. Twin-Towered South Gatehouse (Faces Elderbrook Village!)
    for gx in (-340, 340):
        ob.add_cylinder("MI_CastleStone", gx, -1420, -60, 1060, 215, 200, segs=14, uv_scale=200.0)
        ob.add_cone("MI_CastleSlate", gx, -1420, 1050, 1520, 235, segs=14, uv_scale=180.0)
    ob.add_box("MI_CastleStone", 0, -1420, 680, 620, 250, 420, uv_scale=200.0)  # Gatehouse bridge above arch
    ob.add_window("MI_DarkOakWood", "MI_WarmWindow", 0, -1546, 680, 130, 180, 0.0)
    # Hanging crimson banners on Gatehouse
    ob.add_box("MI_MarketCloth", -340, -1635, 660, 110, 14, 340)
    ob.add_box("MI_MarketCloth",  340, -1635, 660, 110, 14, 340)

    # 5. Soaring Central Citadel Keep (Multi-tiered fortress tower + tall spires!)
    ob.add_box("MI_CastleStone", 0, 280, 660, 1260, 1180, 1320, uv_scale=240.0)
    ob.add_box("MI_CastleStone", 0, 280, 1580, 920, 860, 620, uv_scale=220.0)
    ob.add_gable_roof("MI_CastleSlate", "MI_CastleStone", "MI_DarkOakWood", 0, 280, 1885, 940, 880, 480, overhang=60.0)
    # 4 Keep Turret Spires (iconic fantasy silhouette visible from across the entire valley!)
    for kx in (-580, 580):
        for ky in (-260, 820):
            ob.add_cylinder("MI_CastleStone", kx, ky, 400, 1780, 175, 165, segs=12, uv_scale=200.0)
            ob.add_cone("MI_CastleSlate", kx, ky, 1770, 2380, 205, segs=12, uv_scale=180.0)
    # Tall Central Citadel Spire
    ob.add_cylinder("MI_CastleStone", 0, 280, 1880, 2380, 165, 145, segs=14, uv_scale=180.0)
    ob.add_cone("MI_CastleSlate", 0, 280, 2370, 3050, 185, segs=14, uv_scale=180.0)
    # Warm glowing grand Keep windows facing the village
    for wx in (-280, 0, 280):
        ob.add_window("MI_DarkOakWood", "MI_WarmWindow", wx, -312, 920, 120, 220, 0.0)
    for wx in (-190, 190):
        ob.add_window("MI_DarkOakWood", "MI_WarmWindow", wx, -152, 1560, 110, 190, 0.0)

    ob.save("SM_HilltopCastle.obj")

def build_pine_tree():
    ob = ObjBuilder("SM_PineTree")
    ob.add_cylinder("MI_TreeBark", 0, 0, -40, 760, 42, 12, segs=8, wobble=0.1, seed=7)
    # 6 layered irregular alpine conifer tiers
    tiers = [
        (170, 420, 235), (300, 560, 205), (430, 690, 172),
        (555, 800, 138), (665, 900, 102), (765, 980, 62),
    ]
    for idx, (z0, z1, r) in enumerate(tiers):
        ob.add_cone("MI_FoliageLeaf", 0, 0, z0, z1, r, segs=9, irreg=0.18, seed=20 + idx)
    ob.save("SM_PineTree.obj")

def build_oak_tree():
    ob = ObjBuilder("SM_OakTree")
    # Gnarled trunk + 3 splayed upper branches
    ob.add_cylinder("MI_TreeBark", 0, 0, -40, 340, 56, 36, segs=9, wobble=0.12, seed=31)
    ob.add_cylinder("MI_TreeBark", 45, 20, 260, 500, 24, 14, segs=7)
    ob.add_cylinder("MI_TreeBark", -55, -25, 270, 490, 22, 12, segs=7)
    ob.add_cylinder("MI_TreeBark", -10, 60, 280, 510, 20, 12, segs=7)
    # Multi-lobed organic icosahedral-style canopy clusters (built via layered double-cones)
    clusters = [
        (0, 0, 540, 250, 195),
        (145, 70, 480, 185, 145),
        (-155, -60, 470, 190, 150),
        (-40, 150, 495, 175, 140),
        (70, -140, 465, 170, 135),
        (0, 20, 680, 175, 135),
    ]
    for idx, (cx, cy, cz, rx, hz) in enumerate(clusters):
        ob.add_cone("MI_FoliageLeaf", cx, cy, cz, cz + hz, rx, segs=10, irreg=0.16, seed=50 + idx)
        ob.add_cone("MI_FoliageLeaf", cx, cy, cz, cz - hz * 0.55, rx, segs=10, irreg=0.14, seed=80 + idx)
    ob.save("SM_OakTree.obj")

def build_boulder():
    ob = ObjBuilder("SM_Boulder")
    # Organic multi-faceted alpine rock
    rng = np.random.default_rng(77)
    rings = [(-55, 115), (-10, 165), (55, 148), (115, 95)]
    segs = 10
    ring_pts = []
    for rz, rr in rings:
        pts = []
        for i in range(segs):
            a = 2.0 * math.pi * i / segs
            rad = rr * rng.uniform(0.76, 1.24)
            pts.append((math.cos(a) * rad, math.sin(a) * rad, rz + rng.uniform(-16, 16)))
        ring_pts.append(pts)
    for r in range(len(rings) - 1):
        for i in range(segs):
            j = (i + 1) % segs
            ob.add_quad("MI_MountainRock", ring_pts[r][i], ring_pts[r][j], ring_pts[r + 1][j], ring_pts[r + 1][i], 150.0)
    # Top cap
    vtop = ob.add_v(0, 0, 148); utop = ob.add_uv(0.5, 0.5)
    for i in range(segs):
        j = (i + 1) % segs
        vi = ob.add_v(*ring_pts[-1][i]); vj = ob.add_v(*ring_pts[-1][j])
        ob.add_tri("MI_MountainRock", vi, ob.add_uv(0, 0), vj, ob.add_uv(1, 0), vtop, utop)
    ob.save("SM_Boulder.obj")

def build_village_props():
    # 1. Timber Fence (300 cm segment)
    ob = ObjBuilder("SM_TimberFence")
    ob.add_box("MI_DarkOakWood", -140, 0, 60, 18, 18, 130)
    ob.add_box("MI_DarkOakWood",    0, 0, 60, 16, 16, 126)
    ob.add_box("MI_DarkOakWood",  140, 0, 60, 18, 18, 130)
    ob.add_box("MI_DarkOakWood", 0, 0, 42, 300, 10, 14)
    ob.add_box("MI_DarkOakWood", 0, 0, 92, 300, 10, 14)
    ob.save("SM_TimberFence.obj")

    # 2. Stone Village Well
    ob = ObjBuilder("SM_VillageWell")
    ob.add_cylinder("MI_MedievalStone", 0, 0, -10, 108, 115, 110, segs=14, uv_scale=140.0)
    ob.add_cylinder("MI_CastleStone", 0, 0, 104, 120, 124, 124, segs=14, uv_scale=140.0)
    ob.add_cylinder("MI_RiverWater", 0, 0, 75, 82, 88, 88, segs=12)
    ob.add_box("MI_DarkOakWood", -92, 0, 185, 22, 22, 180)
    ob.add_box("MI_DarkOakWood",  92, 0, 185, 22, 22, 180)
    ob.add_cylinder("MI_DarkOakWood", 0, 0, 190, 190, 10, 10, segs=8)
    ob.add_gable_roof("MI_RoofShingles", "MI_DarkOakWood", "MI_DarkOakWood", 0, 0, 265, 230, 220, 115, overhang=28.0)
    ob.save("SM_VillageWell.obj")

    # 3. Street Lantern Post
    ob = ObjBuilder("SM_StreetLantern")
    ob.add_cylinder("MI_CastleStone", 0, 0, -10, 45, 26, 20, segs=8)
    ob.add_cylinder("MI_DarkOakWood", 0, 0, 40, 325, 13, 10, segs=8)
    ob.add_box("MI_DarkOakWood", 38, 0, 312, 82, 12, 12)
    ob.add_box("MI_CastleStone", 68, 0, 294, 28, 28, 10)
    ob.add_box("MI_WarmWindow",  68, 0, 270, 24, 24, 38)
    ob.add_box("MI_CastleStone", 68, 0, 248, 26, 26, 8)
    ob.save("SM_StreetLantern.obj")

    # 4. Medieval Wooden Cart
    ob = ObjBuilder("SM_WoodenCart")
    ob.add_box("MI_DarkOakWood", 0, 0, 68, 145, 210, 14)
    ob.add_box("MI_DarkOakWood", -68, 0, 98, 12, 210, 54)
    ob.add_box("MI_DarkOakWood",  68, 0, 98, 12, 210, 54)
    ob.add_box("MI_DarkOakWood", 0, 100, 98, 145, 12, 54)
    ob.add_box("MI_DarkOakWood", -48, -145, 68, 12, 95, 12)
    ob.add_box("MI_DarkOakWood",  48, -145, 68, 12, 95, 12)
    # Cargo crates inside cart
    ob.add_box("MI_DarkOakWood", -18, 25, 102, 58, 56, 52)
    ob.add_cylinder("MI_DarkOakWood", 30, -25, 76, 138, 26, 28, segs=10)
    # 2 Wooden wheels (approximated with octagonal hubs + rim boxes)
    for wx in (-82, 82):
        for k in range(8):
            a = k * math.pi / 4.0
            ob.add_box("MI_DarkOakWood", wx, math.cos(a) * 44, 52 + math.sin(a) * 44, 12, 34, 12)
            ob.add_box("MI_DarkOakWood", wx, math.cos(a) * 22, 52 + math.sin(a) * 22, 8, 44, 8)
    ob.save("SM_WoodenCart.obj")

    # 5. Barrel & Crate Cluster
    ob = ObjBuilder("SM_BarrelCluster")
    ob.add_cylinder("MI_DarkOakWood", -38, -20, 0, 92, 32, 36, segs=12)
    ob.add_cylinder("MI_DarkOakWood",  34, -26, 0, 88, 30, 34, segs=12)
    ob.add_box("MI_DarkOakWood", 6, 48, 38, 72, 72, 76)
    ob.save("SM_BarrelCluster.obj")

    # 6. Iron-Banded Medieval Treasure Chest
    ob = ObjBuilder("SM_TreasureChest")
    ob.add_box("MI_DarkOakWood", 0, 0, 32, 118, 76, 64)
    ob.add_box("MI_CastleStone", -48, 0, 34, 12, 82, 68)
    ob.add_box("MI_CastleStone",  48, 0, 34, 12, 82, 68)
    ob.add_box("MI_DarkOakWood", 0, 0, 74, 122, 72, 26)  # Arched lid
    ob.add_box("MI_WarmWindow",  0, -40, 56, 24, 10, 24)  # Golden glowing lockplate!
    ob.save("SM_TreasureChest.obj")

    # 7. Runic Stone Portal Archway (Castle Gate -> Boss Sanctum & Return Portal)
    ob = ObjBuilder("SM_PortalArch")
    ob.add_box("MI_CastleStone", -225, 0, 210, 95, 110, 440)
    ob.add_box("MI_CastleStone",  225, 0, 210, 95, 110, 440)
    ob.add_box("MI_CastleStone",    0, 0, 445, 580, 125, 95)
    ob.add_box("MI_CastleStone",    0, 0, 515, 420, 105, 65)
    # Glowing runic portal energy sheet inside arch
    ob.add_quad("MI_WarmWindow", (-172, 0, 10), (172, 0, 10), (172, 0, 398), (-172, 0, 398), uv_override=[(0, 0), (1, 0), (1, 1), (0, 1)])
    ob.add_quad("MI_WarmWindow", (172, 0, 10), (-172, 0, 10), (-172, 0, 398), (172, 0, 398), uv_override=[(1, 0), (0, 0), (0, 1), (1, 1)])
    ob.save("SM_PortalArch.obj")

    # 8. Lush Village Hedge / Bush Cluster (grounds buildings, fences & riverbanks!)
    ob = ObjBuilder("SM_BushCluster")
    lobes = [(0, 0, 42, 82, 68), (-55, 25, 34, 62, 54), (58, -18, 36, 65, 56), (12, 48, 32, 58, 50)]
    for idx, (lx, ly, lz, rx, hz) in enumerate(lobes):
        ob.add_cone("MI_FoliageLeaf", lx, ly, lz - 24, lz + hz, rx, segs=9, irreg=0.22, seed=200 + idx)
    ob.save("SM_BushCluster.obj")

def build_medieval_characters():
    """Articulated, high-silhouette medieval fantasy character meshes (replaces primitive cylinders!)"""
    # 1. Armored Spellblade Hero (Sleek Dark Steel Cuirass, Layered Pauldrons, Cloak, Knight Helm & Runeblade!)
    ob = ObjBuilder("SM_HeroSpellblade")
    # Leather boots & steel greaves
    ob.add_cylinder("MI_DarkOakWood", -15, 0, 0, 74, 11, 12, segs=8)
    ob.add_cylinder("MI_DarkOakWood",  15, 0, 0, 74, 11, 12, segs=8)
    # Dark steel armored cuirass & flowing dark cloak
    ob.add_cylinder("MI_CastleSlate", 0, 0, 70, 140, 22, 27, segs=10)
    ob.add_box("MI_CastleStone", 0, 18, 86, 44, 8, 88)    # Armored battle mantle/cloak
    ob.add_box("MI_DarkOakWood", 0, 0, 78, 50, 34, 12)    # Sword belt
    # Layered shoulder pauldrons & armored arms
    ob.add_cylinder("MI_CastleStone", -32, 0, 122, 144, 15, 13, segs=8)
    ob.add_cylinder("MI_CastleStone",  32, 0, 122, 144, 15, 13, segs=8)
    ob.add_cylinder("MI_CastleSlate", -34, 0, 78, 126, 9, 10, segs=8)
    ob.add_cylinder("MI_CastleSlate",  34, 0, 78, 126, 9, 10, segs=8)
    # Steel Knight Helm with visor slit (no party-hat cone!)
    ob.add_cylinder("MI_CastleSlate", 0, 0, 142, 174, 15, 14, segs=10)
    ob.add_box("MI_WarmWindow", 0, -14, 158, 16, 4, 4)    # Subtle glowing knight visor
    # Runeblade held angled forward-down at right hand
    ob.add_box("MI_DarkOakWood", 38, -12, 86, 8, 26, 8)   # Crossguard
    ob.add_box("MI_WarmWindow",  38, -46, 90, 5, 64, 11)  # Glowing Runeblade
    ob.save("SM_HeroSpellblade.obj")

    # 2. Medieval Villager NPC (Robe/Tunic, Apron/Cloak, Hooded Head)
    ob = ObjBuilder("SM_VillagerNPC")
    ob.add_cylinder("MI_DarkOakWood", 0, 0, 0, 76, 26, 20, segs=10)
    ob.add_cylinder("MI_MarketCloth", 0, 0, 72, 138, 22, 24, segs=10)
    ob.add_cylinder("MI_DarkOakWood", -28, 0, 82, 132, 8, 9, segs=8)
    ob.add_cylinder("MI_DarkOakWood",  28, 0, 82, 132, 8, 9, segs=8)
    ob.add_cylinder("MI_TimberPlaster", 0, 0, 138, 168, 14, 13, segs=10)
    ob.add_cone("MI_DarkOakWood", 0, 0, 162, 186, 19, segs=10)  # Medieval cap/hood
    ob.save("SM_VillagerNPC.obj")

    # 3. Corrupted Sentinel / Dark Knight Enemy (Spiked dark armor + glowing visor + greatsword)
    ob = ObjBuilder("SM_CorruptedSentinel")
    ob.add_cylinder("MI_CastleStone", -18, 0, 0, 82, 13, 14, segs=8)
    ob.add_cylinder("MI_CastleStone",  18, 0, 0, 82, 13, 14, segs=8)
    ob.add_cylinder("MI_CastleStone", 0, 0, 78, 162, 28, 34, segs=10)
    ob.add_cone("MI_CastleSlate", -40, 0, 148, 184, 18, segs=6)  # Spiked pauldrons
    ob.add_cone("MI_CastleSlate",  40, 0, 148, 184, 18, segs=6)
    ob.add_cylinder("MI_CastleStone", 0, 0, 162, 198, 17, 15, segs=8)
    ob.add_box("MI_WarmWindow", 0, -16, 180, 22, 6, 8)           # Glowing visor
    ob.add_box("MI_CastleSlate", 48, -56, 118, 10, 96, 18)       # Greatsword
    ob.save("SM_CorruptedSentinel.obj")

def main():
    generate_all_textures()
    print("Generating 17+ high-detail multi-material medieval 3D meshes...")
    build_valley_terrain()
    build_river_surface()
    build_cottage_small()
    build_cottage_two_story()
    build_tavern_golden_griffin()
    build_blacksmith_forge()
    build_market_stall()
    build_stone_bridge()
    build_hilltop_castle()
    build_pine_tree()
    build_oak_tree()
    build_boulder()
    build_village_props()
    build_medieval_characters()
    meshes = sorted(os.listdir(MESH_DIR))
    texs = sorted(os.listdir(TEX_DIR))
    print(f"DONE! Generated {len(meshes)} OBJ meshes and {len(texs)} PBR textures.")

if __name__ == "__main__":
    main()
