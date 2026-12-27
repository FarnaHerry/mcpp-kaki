"""宗门徽记生成器：data/sects.json 的 4 个宗门各生成一枚 24×24 华丽像素徽章。

产出：assets/textures/sects/sect_<id>.png、sect_sheet.png (4×1)、manifest.json；
docs/art/sect_preview.png 为 ×6 预览。顺序按 id 排序，manifest 记录格子坐标。
确定性：同参数重跑 bit-identical；可用 validate.py --module sect_emblem_sprites 校验。
"""

from __future__ import annotations

import json
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

from pixel_lib import Canvas, fill_region, finish, outline_ring, preview, save_png, sheet, thin_cavities  # noqa: E402

FRAME = 24
COLS = 4
ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
OUT_DIR = os.path.join(ROOT, "assets", "textures", "sects")
PREVIEW_DIR = os.path.join(ROOT, "docs", "art")
OUTLINE = (22, 18, 32, 255)

PALETTE: dict[str, tuple[int, int, int, int]] = {
    ".": (0, 0, 0, 0),
    # 金属 / 光泽 / 玉白
    "W": (248, 250, 246, 255),  # 纯白高光
    "S": (200, 214, 228, 255),  # 银辉
    "M": (122, 140, 166, 255),  # 钢灰
    "G": (242, 198, 78, 255),   # 赤金
    "Y": (255, 242, 160, 255),  # 亮金
    "g": (168, 118, 40, 255),   # 暗铜金
    # 蜀山靛蓝剑意
    "B": (62, 118, 206, 255),   # 宝蓝
    "b": (36, 62, 124, 255),    # 靛蓝底
    "N": (28, 38, 76, 255),     # 深霄蓝
    "C": (118, 228, 242, 255),  # 剑气青
    "I": (196, 244, 255, 255),  # 冰白寒光
    # 昆仑道玉太极
    "J": (128, 224, 188, 255),  # 昆仑翠玉
    "j": (58, 144, 120, 255),   # 暗玉
    "K": (32, 34, 52, 255),     # 玄墨阴
    "T": (82, 182, 152, 255),   # 碧青
    # 蓬莱沧海仙岛
    "A": (92, 208, 216, 255),   # 海青浪
    "a": (44, 122, 156, 255),   # 深海蓝
    "P": (56, 152, 102, 255),   # 仙松翠
    "p": (32, 92, 68, 255),     # 暗松绿
    "Z": (236, 196, 138, 255),  # 暖金天光
    # 魔罗赤煞妖瞳
    "R": (222, 48, 56, 255),    # 猩红
    "r": (132, 22, 36, 255),    # 暗血红
    "D": (54, 24, 38, 255),     # 玄魔黑紫
    "O": (250, 124, 48, 255),   # 烈焰橙
    "E": (255, 222, 86, 255),   # 妖瞳金黄
}

# 每个徽记精确 20×20，居中绘制在 24×24 画布 (2..21, 2..21)。
# finish() 落 1px 描边 (1..22, 1..22)，四周严格保留 1px 透明安全边距。
EMBLEM_GRIDS: dict[str, list[str]] = {
    # 昆仑道宗 — 玉金八角印玺，上负雪山双峰（深靛夜空反衬）、中嵌均衡阴阳太极轮
    "kunlun": [
        "......GGGGGGGG......",
        "....GGJTTTTTTJGG....",
        "...GJTTbbbbbbTTJG...",
        "..GJTbbWWbbWWbbTJG..",
        ".GJTbbWWWWWWWWbbTJG.",
        ".GTbbWWSSWWSSWWbbTG.",
        "GJTbbSSSSSSSSSSbbTJG",
        "GTTJJJGGGGGGGGJJJTTG",
        "GTJJJGGWWKKKKGGJJJTG",
        "GTJJGWKWWKKKKKGJJJTG",
        "GTJJGWWWWKKKKKGJJJTG",
        "GTJJGWWWWKKKKKGJJJTG",
        "GTJJGWWWWWKKKKGJJJTG",
        "GTTJJGWWWWKWKGJJJTTG",
        "GJTJJJGGGKKGGGJJJTJG",
        ".GTJJJGGGGGGGGJJJTG.",
        ".GJgJTJJJJJJJJTJgJG.",
        "..GgGJTJJJJJJTJGgG..",
        "...gGGgTTTTTTgGGg...",
        ".....ggGGGGGGgg.....",
    ],
    # 魔罗教 — 玄铁尖角魔纹盾，双道猩红新月合抱对称赤金竖瞳妖眼
    "moluo": [
        "R........RR........R",
        "RR......RSSR......RR",
        "RRO....rROORr....ORR",
        ".rRO..rRDYYDRr..ORr.",
        ".rRRrrRRDOODRRrrRRr.",
        "..rRRDDRDRRDRRDDRr..",
        "..rRDDRROEEORRDDRr..",
        ".rRRDRROEWWEORRDRRr.",
        ".rRRDROEWKKEEORDRRr.",
        ".rRRDROEWKKEEORDRRr.",
        ".rRRDROEWKKEEORDRRr.",
        "..rRDRROEKKEORRDRr..",
        "..rRRDRROEEORRDDRr..",
        "...rRRDRDOODRRDRr...",
        "...rRRDDDRRDDDRRr...",
        "....rRRDDggDDRRr....",
        ".....rrRggggRrr.....",
        "......rrggggRr......",
        ".......rRRRRr.......",
        "........rrrr........",
    ],
    # 蓬莱仙岛 — 鎏金海徽圆章，深海青天映白鹤展翅（丹顶红冠），下方沧海浪涌托翠岛仙松
    "penglai": [
        "......GGGGGGGG......",
        "....GGbbbbbbbbGG....",
        "...GbbBBBBBBBBbbG...",
        "..GbBBWWWWWWWWBBbG..",
        ".GbBWWWBBBBBBWWWBBG.",
        ".GbBWWWWBRBWWWWBBbG.",
        "GbbBBWWWWWWWWWBBbbBG",
        "GbbBBBBWWSSWWBBBBbbG",
        "GaaAAAAaSSPPaAAAAaaG",
        "GAAaaAAaaPPPaaAAaaAG",
        "GaaaAAaaPPPPaaAAaaaG",
        "GAaaWWaaPPPPaaWWaaAG",
        "GaAWWWWaaPPaaWWWWaAG",
        "GaaAAAAaaPPaaAAAAaaG",
        "GaAAaaaaAAAAaaaaAAaG",
        ".GaAAAWWAAAAWWAAAaG.",
        ".gGaAAAaaaaaaAAAaGg.",
        "..gGaaAAAAAAAAaaGg..",
        "...gGGaaaaaaaaGGg...",
        ".....ggGGGGGGgg.....",
    ],
    # 蜀山剑派 — 靛蓝凌霄飞剑纹章，银青双翼剑格护持通天利剑
    "shushan": [
        ".........WW.........",
        "........SWWI........",
        "........SWWI........",
        ".......SSWWII.......",
        ".......SCWWIC.......",
        "W.....BSCWWICSB....W",
        "SW...BBSCWWICSBB..WS",
        "CSW.BBbSCWWICSbBBWSC",
        ".CSBBbbGCWWIGbbBBSC.",
        ".CCbBbbGYYYYGbbBBCC.",
        "..BBbbgGGYYGGgbbBB..",
        "..bNbGGgGWWGgGGbNb..",
        "...NbGGGGWWGGGGbN...",
        "...NNbBgGGGGgBbNN...",
        "....NNbBgGGgBbNN....",
        ".....NNbGGGGbNN.....",
        "......NNgYYgNN......",
        ".......NgGGgN.......",
        "........gGGg........",
        ".........gg.........",
    ],
}


def _check_grid_shape(sect_id: str, grid: list[str]) -> None:
    if len(grid) != 20:
        raise ValueError(f"{sect_id}: expected 20 rows, got {len(grid)}")
    for y, row in enumerate(grid):
        if len(row) != 20:
            raise ValueError(f"{sect_id} row {y}: expected 20 cols, got {len(row)}")
        for ch in row:
            if ch not in PALETTE:
                raise KeyError(f"{sect_id}: unknown palette key {ch!r}")


def draw_emblem(sect_id: str) -> Canvas:
    grid = EMBLEM_GRIDS[sect_id]
    _check_grid_shape(sect_id, grid)
    c = Canvas(FRAME, FRAME)
    ox, oy = 2, 2
    for y, row in enumerate(grid):
        for x, ch in enumerate(row):
            col = PALETTE[ch]
            if col[3] > 0:
                c.px(ox + x, oy + y, col)
    return c


def render(sect_id: str):
    c = draw_emblem(sect_id)
    for _ in range(3):
        c.seal_holes(2)
        solid = c.a[..., 3] > 0
        thin = thin_cavities(solid | outline_ring(solid), 2)
        if not thin:
            break
        for comp in thin:
            fill_region(c, comp)
    return finish(c, OUTLINE, light=1.06, dark=0.88, bottom=0.92)


def sect_ids() -> list[str]:
    with open(os.path.join(ROOT, "data", "sects.json"), encoding="utf-8") as f:
        return sorted(row["id"] for row in json.load(f))


def iter_assets() -> list[dict]:
    ids = sect_ids()
    return [{
        "group": "sects",
        "frame": (FRAME, FRAME),
        "anchor": (12, 23),
        "air_ok": set(ids),
        "states": {sid: [render(sid)] for sid in ids},
    }]


def main():
    ids = sect_ids()
    missing = [sid for sid in ids if sid not in EMBLEM_GRIDS]
    if missing:
        raise KeyError(f"未覆盖的宗门徽记: {missing}")
    images = [render(sid) for sid in ids]
    os.makedirs(OUT_DIR, exist_ok=True)
    entries = {}
    for i, (sid, img) in enumerate(zip(ids, images)):
        save_png(img, os.path.join(OUT_DIR, f"sect_{sid}.png"))
        entries[sid] = {"col": i % COLS, "row": i // COLS}
    atlas = sheet(images, FRAME, FRAME, COLS)
    save_png(atlas, os.path.join(OUT_DIR, "sect_sheet.png"))
    manifest = {
        "generator": "tools/pixelart/sect_emblem_sprites.py",
        "frame_size": FRAME,
        "sheet": "sect_sheet.png",
        "sheet_cols": COLS,
        "sheet_rows": (len(ids) + COLS - 1) // COLS,
        "sects": entries,
    }
    with open(os.path.join(OUT_DIR, "manifest.json"), "w", encoding="utf-8") as f:
        json.dump(manifest, f, ensure_ascii=False, indent=2, sort_keys=True)
        f.write("\n")
    os.makedirs(PREVIEW_DIR, exist_ok=True)
    save_png(preview(atlas, scale=6, fw=FRAME, fh=FRAME), os.path.join(PREVIEW_DIR, "sect_preview.png"))
    print(f"[pixelart] {len(ids)} 宗门徽记 → {os.path.relpath(OUT_DIR, ROOT)}")


if __name__ == "__main__":
    main()
