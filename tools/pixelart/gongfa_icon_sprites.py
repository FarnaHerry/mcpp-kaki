"""全功法图标生成器：data/gongfas.json 的每个 id 都有独立 16×16 像素图标。

产出：assets/textures/gongfas/gongfa_<id>.png、gongfa_sheet.png (3×3)、manifest.json；
docs/art/gongfa_preview.png 为 ×8 预览。图标顺序按 id 排序，manifest 记录格子坐标。
确定性：同参数重跑 bit-identical；可用 validate.py --module gongfa_icon_sprites 校验。
"""

from __future__ import annotations

import json
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

from pixel_lib import Canvas, fill_region, finish, outline_ring, preview, save_png, sheet, thin_cavities  # noqa: E402

FRAME = 16
COLS = 3
ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
OUT_DIR = os.path.join(ROOT, "assets", "textures", "gongfas")
PREVIEW_DIR = os.path.join(ROOT, "docs", "art")

OUTLINE = (30, 27, 43, 255)

# 公共调色板
PALETTE = {
    ".": None,
    # 纸/玉/白/高光
    "W": (248, 249, 245, 255),
    "P": (236, 222, 184, 255),
    "p": (205, 184, 138, 255),
    # 棕/革/铜（莽牛劲）
    "B": (166, 101, 56, 255),
    "b": (122, 68, 38, 255),
    "H": (232, 220, 190, 255),  # 牛角象牙
    "h": (191, 174, 140, 255),
    # 钢/铁（铁布衫）
    "S": (182, 198, 214, 255),
    "s": (118, 134, 152, 255),
    "d": (74, 86, 104, 255),
    # 金/黄（金刚诀、大品天仙诀）
    "G": (246, 206, 86, 255),
    "g": (206, 148, 44, 255),
    "A": (255, 236, 148, 255),
    "K": (148, 96, 28, 255),
    # 朱红/绯红（龙象功、点缀）
    "R": (214, 72, 62, 255),
    "r": (150, 40, 44, 255),
    # 青/碧/蓝（吐纳诀）
    "C": (106, 214, 222, 255),
    "c": (56, 152, 176, 255),
    "T": (196, 244, 244, 255),
    # 紫/霞（紫霞功）
    "V": (168, 104, 206, 255),
    "v": (108, 56, 148, 255),
    "M": (236, 156, 186, 255),  # 霞粉
    "m": (248, 198, 152, 255),  # 朝霞橙金
    # 玄墨/深蓝/星（太玄经）
    "N": (58, 66, 118, 255),
    "n": (38, 42, 78, 255),
    "I": (112, 142, 214, 255),
    # 翡翠/青玉（太清经）
    "J": (118, 206, 168, 255),
    "j": (68, 152, 122, 255),
    "Q": (204, 240, 222, 255),
}


def _grid(c: Canvas, rows: list[str], ox: int = 2, oy: int = 2) -> None:
    if len(rows) != 12 or any(len(r) != 12 for r in rows):
        raise ValueError("图标网格必须为 12×12（保留 1px 描边 + 1px 透明边距）")
    for y, row in enumerate(rows):
        for x, ch in enumerate(row):
            col = PALETTE[ch]
            if col is not None:
                c.px(ox + x, oy + y, col)


# 9 门功法：体修偏暖/金属/古拙，法修偏清越/星辉/仙玉；全部 12×12 落在 [2..13]
GRIDS: dict[str, list[str]] = {
    # 莽牛劲（体·凡）：象牙弯角 + 赤褐牛皮秘籍 + 铜扣
    "mang_niu_jin": [
        ".H........H.",
        "Hhh......hhH",
        ".hHbbggbbHh.",
        "..bBBBBBBb..",
        "..bBGGGGbB..",
        "..bBgAAgbB..",
        "..bBGGGGbB..",
        "..bBBBBBBb..",
        "..bBPpPBbb..",
        "..bBBBBBBb..",
        "..bggPPggb..",
        "...bbbbbb...",
    ],
    # 铁布衫（体·黄）：精钢圆盾 + 十字加强筋 + 铜铆钉
    "tie_bu_shan": [
        "..dddddddd..",
        ".dSSSSSSSSd.",
        ".dSWWssSSsd.",
        ".dSWdggdsSd.",
        ".dSSgAAgSSd.",
        ".dSddggddSd.",
        ".dSSsSSsSSd.",
        "..dSsSSsSd..",
        "..dsSGGSsd..",
        "...dsSSsd...",
        "....dssd....",
        ".....dd.....",
    ],
    # 金刚诀（体·地）：明黄卷轴 + 炽金金刚杵徽章 + 朱玉心
    "jin_gang_jue": [
        ".gAAAAAAAAg.",
        ".KGGGGGGGGK.",
        "..PPgAAgPP..",
        "..PgGrrGgP..",
        ".gGGgrrgGGg.",
        ".gGgGAAgGgG.",
        ".gGpgGGgpGg.",
        "..PgGrrGgP..",
        "..PPgGGgPP..",
        "..ppgAAgpp..",
        ".KGGGGGGGGK.",
        ".gAAAAAAAAg.",
    ],
    # 龙象功（体·天）：朱红龙象宝牌 + 双弯象牙 + 碧青龙珠
    "long_xiang_gong": [
        "HH..cTTc..HH",
        "Hhh.cCCc.hhH",
        ".hgrRRRRrgh.",
        "..rRGGGGrr..",
        "..rRGAAgrr..",
        "..rRRRRRRr..",
        "..rRgCCgRr..",
        "..rRRTTcRr..",
        "..rRGGGGrr..",
        "...rRggRr...",
        "...rrRRrr...",
        "....rrrr....",
    ],
    # 吐纳诀（法·凡）：清青双旋灵气太极涡（敞口≥2px，防被封洞成实心球）
    "tu_na_jue": [
        "..ccTTTTTc..",
        ".cTTWWWWWc..",
        "cTTc........",
        "cTc..cTTTc..",
        "cTc.cTWWTTc.",
        "cTc.cTWGGTc.",
        "cTc..cTTTc..",
        "cTc.........",
        ".cTTc...cTc.",
        "..cTTWWTTc..",
        "...cTTTTc...",
        "....cccc....",
    ],
    # 紫霞功（法·黄）：宽幅层叠紫霞祥云 + 朝霞金日探头
    "zi_xia_gong": [
        "....mAAm....",
        "...mGWWGm...",
        "..mMMMMMMm..",
        "............",
        "..VVV..VVV..",
        ".VMMMVVMMMV.",
        "VVVVMMMMVVVV",
        "VMMVVWWVVMMV",
        "vVVVVVVVVVVv",
        ".vvVVMMVVvv.",
        "..vvvvvvvv..",
        "............",
    ],
    # 太玄经（法·地）：玄墨星宿古册 + 银框 + 清晰四芒北斗星轨
    "tai_xuan_jing": [
        ".ssNNNNNNss.",
        ".sNNNNNWNNs.",
        ".sNNNnWWWns.",
        ".sNNNNNWNNs.",
        ".sNNNnNnNNs.",
        ".sNnIInNNNs.",
        ".sNNnNInNNs.",
        ".sNnnNNnWns.",
        ".sNIINNIIIs.",
        ".sNNNNNNnNs.",
        ".sNNnnnnNNs.",
        ".ssnnnnnnss.",
    ],
    # 太清经（法·天）：青玉竹简仙卷 + 双金轴头 + 对称玉白菱形道印
    "tai_qing_jing": [
        "gGQQQQQQQQGg",
        "KgJJJJJJJJgK",
        "..jJJJJJJj..",
        "..jJQWWQJj..",
        "..jJWWWWJj..",
        "..jJWJJWJj..",
        "..jJWAAWJj..",
        "..jJWJJWJj..",
        "..jJWWWWJj..",
        "..jJQWWQJj..",
        "KgJJJJJJJJgK",
        "gGQQQQQQQQGg",
    ],
    # 大品天仙诀（法·仙）：煌煌金仙仙碑 + 穹顶白光冠 + 对称仙青道纹 + 绯红底坠
    "da_pin_tian_xian_jue": [
        "...AAWWAA...",
        "..gGAAAAAg..",
        "..GGWCCWGG..",
        "..GAWccWAG..",
        "..GGcWWcGG..",
        "..gGWWWWgg..",
        "..gGAccAGg..",
        "..gGWccWGg..",
        "..gGAWWAGg..",
        "..KGGGGGGK..",
        "..KrRAArrK..",
        "...KrrrrK...",
    ],
}


def draw_icon(gongfa_id: str) -> Canvas:
    if gongfa_id not in GRIDS:
        raise KeyError(f"未覆盖的功法图标: {gongfa_id}")
    c = Canvas(FRAME, FRAME)
    _grid(c, GRIDS[gongfa_id], ox=2, oy=2)
    return c


def render(gongfa_id: str):
    c = draw_icon(gongfa_id)
    for _ in range(3):
        c.seal_holes(2)
        solid = c.a[..., 3] > 0
        thin = thin_cavities(solid | outline_ring(solid), 2)
        if not thin:
            break
        for comp in thin:
            fill_region(c, comp)
    return finish(c, OUTLINE, light=1.06, dark=0.88, bottom=0.92)


def gongfa_ids() -> list[str]:
    with open(os.path.join(ROOT, "data", "gongfas.json"), encoding="utf-8") as f:
        return sorted(row["id"] for row in json.load(f))


def iter_assets() -> list[dict]:
    ids = gongfa_ids()
    return [{"group": "gongfas", "frame": (FRAME, FRAME), "anchor": (8, 15),
             "air_ok": set(ids),
             "states": {gid: [render(gid)] for gid in ids}}]


def main():
    ids = gongfa_ids()
    images = [render(gid) for gid in ids]
    os.makedirs(OUT_DIR, exist_ok=True)
    entries = {}
    for i, (gid, img) in enumerate(zip(ids, images)):
        save_png(img, os.path.join(OUT_DIR, f"gongfa_{gid}.png"))
        entries[gid] = {"col": i % COLS, "row": i // COLS}
    atlas = sheet(images, FRAME, FRAME, COLS)
    save_png(atlas, os.path.join(OUT_DIR, "gongfa_sheet.png"))
    manifest = {
        "generator": "tools/pixelart/gongfa_icon_sprites.py",
        "frame_size": FRAME,
        "sheet": "gongfa_sheet.png",
        "sheet_cols": COLS,
        "sheet_rows": (len(ids) + COLS - 1) // COLS,
        "gongfas": entries,
    }
    with open(os.path.join(OUT_DIR, "manifest.json"), "w", encoding="utf-8") as f:
        json.dump(manifest, f, ensure_ascii=False, indent=2, sort_keys=True)
        f.write("\n")
    os.makedirs(PREVIEW_DIR, exist_ok=True)
    save_png(preview(atlas, scale=8, fw=FRAME, fh=FRAME), os.path.join(PREVIEW_DIR, "gongfa_preview.png"))
    print(f"[pixelart] {len(ids)} 功法图标 → {os.path.relpath(OUT_DIR, ROOT)}")


if __name__ == "__main__":
    main()
