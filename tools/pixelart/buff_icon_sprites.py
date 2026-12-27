"""Buff/状态图标生成器：覆盖 data/buffs.json 全部 19 个状态（16×16）。

产出：assets/textures/buffs/buff_<id>.png、buff_sheet.png、manifest.json；
docs/art/buff_preview.png 为 ×8 预览。
确定性：同参数重跑 bit-identical；可用 validate.py --module buff_icon_sprites 校验。
"""

from __future__ import annotations

import json
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

from pixel_lib import (  # noqa: E402
    Canvas,
    fill_region,
    finish,
    outline_ring,
    preview,
    save_png,
    sheet,
    thin_cavities,
)

FRAME = 16
COLS = 5
ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
OUT_DIR = os.path.join(ROOT, "assets", "textures", "buffs")
PREVIEW_DIR = os.path.join(ROOT, "docs", "art")

OUTLINE = (28, 24, 38, 255)
WHITE = (246, 248, 244, 255)
GOLD = (234, 194, 82, 255)
RED = (218, 68, 60, 255)
ORANGE = (240, 138, 48, 255)
GREEN = (88, 178, 98, 255)
CYAN = (96, 206, 232, 255)
BLUE = (72, 130, 212, 255)
PURPLE = (154, 96, 196, 255)
BROWN = (156, 108, 62, 255)
GRAY = (118, 122, 136, 255)
INK = (48, 46, 62, 255)


def _shield(c: Canvas, color, hi=WHITE, core=GOLD):
    c.blob([(8, 2), (13, 4), (12, 10), (8, 14), (4, 10), (3, 4)], color)
    c.blob([(8, 4), (11, 5), (10, 9), (8, 11), (6, 9), (5, 5)], hi)
    c.rect(7, 6, 2, 4, core)


def _flame(c: Canvas, outer, inner=WHITE):
    c.blob([(8, 2), (12, 7), (12, 12), (8, 14), (4, 12), (4, 7)], outer)
    c.blob([(8, 6), (10, 9), (9, 12), (7, 12), (6, 9)], inner)


def _rice_bowl(c: Canvas, fill_col, level: int):
    # 碗身收底，显出碗形轮廓
    c.blob([(2, 8), (13, 8), (11, 12), (10, 13), (5, 13), (4, 12)], BROWN)
    c.hline(4, 11, 12, GOLD)
    if level >= 1:
        c.rect(4, 7, 8, 2, fill_col)
    if level >= 2:
        c.ellipse(7.5, 6.2, 3.8, 2.2, WHITE)
    if level >= 3:
        c.ellipse(7.5, 5.8, 4.0, 2.6, WHITE)
        c.px(6, 4, GOLD)
        c.px(9, 4, GOLD)
        c.line(10, 6, 13, 3, GOLD, 1)


def _heart(c: Canvas, color, hi):
    c.ellipse(5.5, 6.0, 2.5, 2.5, color)
    c.ellipse(9.8, 6.0, 2.5, 2.5, color)
    c.blob([(3, 7), (12, 7), (7.5, 13)], color)
    c.px(5, 5, hi)
    c.px(4, 6, hi)
    c.px(9, 5, hi)


def draw_icon(buff_id: str) -> Canvas:
    c = Canvas(FRAME, FRAME)
    if buff_id == "buff_bing_xin":
        # 冰心：冰晶之心
        _heart(c, CYAN, WHITE)
        c.px(7, 9, WHITE)
        c.px(8, 10, (196, 246, 255, 255))
    elif buff_id == "buff_chi_yan":
        _flame(c, RED, (255, 224, 108, 255))
    elif buff_id == "buff_jin_gang":
        _shield(c, GOLD, (252, 236, 152, 255), WHITE)
    elif buff_id == "buff_tu_dun":
        _shield(c, BROWN, (204, 158, 96, 255), GOLD)
    elif buff_id == "buff_shen_wai":
        # 身外化身：双影并立
        c.ellipse(5, 4.5, 1.8, 1.8, GOLD)
        c.rect(4, 7, 2, 6, GOLD)
        c.px(3, 8, GOLD)
        c.ellipse(10.5, 4.5, 1.8, 1.8, CYAN)
        c.rect(10, 7, 2, 6, CYAN)
        c.px(12, 8, CYAN)
        c.px(5, 4, WHITE)
        c.px(10, 4, WHITE)
    elif buff_id == "buff_xuan_gui":
        # 玄龟护体：六角龟甲
        c.blob([(8, 2), (13, 5), (13, 11), (8, 14), (3, 11), (3, 5)], (48, 124, 118, 255))
        c.blob([(8, 4), (11, 6), (11, 10), (8, 12), (5, 10), (5, 6)], (98, 188, 178, 255))
        c.hline(5, 11, 8, INK)
        c.vline(8, 4, 12, INK)
    elif buff_id == "buff_fullness_low":
        _rice_bowl(c, (218, 214, 198, 255), 1)
    elif buff_id == "buff_fullness_mid":
        _rice_bowl(c, WHITE, 2)
    elif buff_id == "buff_fullness_high":
        _rice_bowl(c, WHITE, 3)
    elif buff_id == "buff_hunger":
        # 饥饿：空碗裂纹+暗红警示
        c.blob([(3, 8), (13, 8), (11, 13), (5, 13)], GRAY)
        c.hline(4, 12, 8, INK)
        c.line(8, 8, 7, 12, RED, 1)
        c.rect(7, 3, 2, 3, RED)
        c.px(7, 7, RED)
    elif buff_id == "buff_ren_shen_guo":
        # 人参果：胖娃娃灵果
        c.line(8, 3, 8, 5, GREEN, 1)
        c.px(9, 3, GREEN)
        c.px(10, 3, GREEN)
        c.ellipse(8, 7.5, 3.2, 2.8, (242, 204, 132, 255))
        c.ellipse(8, 11.2, 3.8, 3.0, (246, 224, 172, 255))
        c.px(7, 7, INK)
        c.px(9, 7, INK)
        c.px(6, 10, WHITE)
    elif buff_id == "buff_lianti":
        # 炼体：赤铜铁拳（四指分缝+侧拇指+护腕）
        c.rect(4, 4, 9, 6, (214, 126, 76, 255))
        c.hline(4, 12, 4, (244, 182, 130, 255))
        c.vline(6, 4, 7, INK)
        c.vline(8, 4, 7, INK)
        c.vline(10, 4, 7, INK)
        c.rect(3, 7, 2, 3, (238, 162, 108, 255))
        c.rect(5, 10, 7, 3, GOLD)
        c.hline(5, 11, 10, WHITE)
    elif buff_id == "buff_xuan_long":
        # 玄龙：盘旋青金龙首
        c.blob([(3, 11), (5, 4), (10, 3), (12, 7), (13, 10), (11, 12), (4, 12)], BLUE)
        c.line(5, 4, 3, 2, GOLD, 1)
        c.line(9, 4, 12, 2, GOLD, 1)
        c.rect(8, 6, 2, 2, GOLD)
        c.px(9, 6, WHITE)
        c.hline(8, 12, 10, INK)
        c.px(11, 10, WHITE)
        c.px(9, 10, WHITE)
    elif buff_id == "buff_dao_xin_bu_wen":
        # 道心不稳：裂痕紫心
        _heart(c, PURPLE, (224, 180, 248, 255))
        c.line(7, 6, 6, 8, INK, 1)
        c.line(6, 8, 8, 10, INK, 1)
        c.line(8, 10, 7, 12, RED, 1)
    elif buff_id == "buff_xuan_ming":
        # 玄冥归元：暗蓝水漩涡
        c.ellipse(8, 8, 5.2, 5.2, (36, 78, 132, 255))
        c.ellipse(8, 8, 3.6, 3.6, CYAN)
        c.ellipse(8, 8, 1.8, 1.8, WHITE)
        c.px(11, 5, WHITE)
        c.px(4, 11, CYAN)
    elif buff_id == "buff_chang_sheng":
        # 长生：翡翠仙桃
        c.blob([(8, 3), (12, 6), (12, 11), (8, 13), (4, 11), (4, 6)], (242, 152, 168, 255))
        c.blob([(8, 4), (10, 7), (9, 11), (6, 10), (5, 7)], (255, 214, 216, 255))
        c.line(4, 11, 6, 13, GREEN, 2)
        c.line(12, 11, 10, 13, GREEN, 2)
        c.px(7, 5, WHITE)
    elif buff_id == "buff_ti_hu":
        # 醍醐：金光玉露滴
        c.blob([(8, 2), (12, 8), (11, 13), (8, 14), (5, 13), (4, 8)], GOLD)
        c.blob([(7, 8), (9, 9), (8, 12), (6, 11)], WHITE)
        c.px(5, 4, WHITE)
        c.px(11, 5, WHITE)
    elif buff_id == "buff_dan_du":
        # 丹毒：毒雾骷髅珠
        c.ellipse(7.5, 7.2, 4.4, 3.8, (112, 176, 62, 255))
        c.rect(5, 10, 5, 3, (88, 148, 48, 255))
        c.rect(5, 6, 2, 2, INK)
        c.rect(8, 6, 2, 2, INK)
        c.px(7, 9, INK)
        c.px(6, 11, INK)
        c.px(8, 11, INK)
        c.px(4, 3, PURPLE)
        c.px(12, 11, PURPLE)
        c.px(12, 4, (166, 224, 92, 255))
    elif buff_id == "buff_zhan_tan":
        # 旃檀佛光：金莲座+燃香+佛光圈
        c.ellipse(7.5, 11.2, 4.8, 2.2, GOLD)
        c.ellipse(7.5, 10.2, 3.4, 1.5, (252, 232, 142, 255))
        c.vline(7, 4, 10, ORANGE)
        c.vline(8, 4, 10, GOLD)
        c.px(7, 3, WHITE)
        c.px(8, 3, RED)
        c.ellipse(7.5, 5.2, 4.2, 2.2, (252, 228, 124, 255))
        c.ellipse(7.5, 5.2, 2.5, 1.1, (72, 44, 28, 255))
        c.vline(7, 4, 10, ORANGE)
        c.vline(8, 4, 10, GOLD)
        c.px(7, 3, WHITE)
    else:
        raise KeyError(f"未覆盖的 Buff 图标: {buff_id}")
    return c


def render(buff_id: str):
    c = draw_icon(buff_id)
    for _ in range(3):
        c.seal_holes(2)
        solid = c.a[..., 3] > 0
        thin = thin_cavities(solid | outline_ring(solid), 2)
        if not thin:
            break
        for comp in thin:
            fill_region(c, comp)
    return finish(c, OUTLINE, light=1.06, dark=0.88, bottom=0.92)


def buff_ids() -> list[str]:
    with open(os.path.join(ROOT, "data", "buffs.json"), encoding="utf-8") as f:
        return sorted(row["id"] for row in json.load(f))


def iter_assets() -> list[dict]:
    ids = buff_ids()
    return [{"group": "buffs", "frame": (FRAME, FRAME), "anchor": (8, 15),
             "air_ok": set(ids),
             "states": {bid: [render(bid)] for bid in ids}}]


def main():
    ids = buff_ids()
    images = [render(bid) for bid in ids]
    os.makedirs(OUT_DIR, exist_ok=True)
    entries = {}
    for i, (bid, img) in enumerate(zip(ids, images)):
        save_png(img, os.path.join(OUT_DIR, f"{bid}.png"))
        entries[bid] = {"col": i % COLS, "row": i // COLS}
    atlas = sheet(images, FRAME, FRAME, COLS)
    save_png(atlas, os.path.join(OUT_DIR, "buff_sheet.png"))
    manifest = {
        "generator": "tools/pixelart/buff_icon_sprites.py",
        "frame_size": FRAME,
        "sheet": "buff_sheet.png",
        "sheet_cols": COLS,
        "sheet_rows": (len(ids) + COLS - 1) // COLS,
        "buffs": entries,
    }
    with open(os.path.join(OUT_DIR, "manifest.json"), "w", encoding="utf-8") as f:
        json.dump(manifest, f, ensure_ascii=False, indent=2, sort_keys=True)
        f.write("\n")
    os.makedirs(PREVIEW_DIR, exist_ok=True)
    save_png(preview(atlas, scale=8, fw=FRAME, fh=FRAME), os.path.join(PREVIEW_DIR, "buff_preview.png"))
    print(f"[pixelart] {len(ids)} Buff 图标 → {os.path.relpath(OUT_DIR, ROOT)}")


if __name__ == "__main__":
    main()
