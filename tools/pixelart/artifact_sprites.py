"""法宝独立图标生成器：覆盖 data/artifacts.json 全部 7 件法宝（16×16）。

其中 ba_gua_lu / ba_jiao_shan / ding_feng_zhu / kun_xian_sheng 复用 item_sprites 的画法，
补齐 items.json 中缺失的 fei_jian（飞剑）/ xuan_tie_ta（玄铁塔）/ zhao_yao_hu（照妖葫）。
产出：assets/textures/artifacts/artifact_<id>.png、artifact_sheet.png、manifest.json；
docs/art/artifact_preview.png 为 ×8 预览。
确定性：同参数重跑 bit-identical；可用 validate.py --module artifact_sprites 校验。
"""

from __future__ import annotations

import json
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

from item_sprites import (  # noqa: E402
    CYAN,
    GOLD,
    GREEN,
    INK,
    OUTLINE,
    PURPLE,
    RED,
    WHITE,
    draw_icon as draw_item_icon,
)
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
COLS = 4
ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
OUT_DIR = os.path.join(ROOT, "assets", "textures", "artifacts")
PREVIEW_DIR = os.path.join(ROOT, "docs", "art")

IRON = (76, 82, 98, 255)
IRON_HI = (132, 142, 164, 255)
GOURD_GOLD = (218, 162, 62, 255)
GOURD_DARK = (154, 98, 36, 255)
SPIRIT_BLUE = (118, 214, 240, 255)


def _draw_fei_jian() -> Canvas:
    """飞剑：御空流光仙剑，斜指右上，带青白剑气尾迹。"""
    c = Canvas(FRAME, FRAME)
    # 剑气拖尾（左下方淡淡流光）
    c.line(3, 12, 5, 10, (92, 186, 216, 255), 1)
    c.line(5, 13, 7, 11, (148, 224, 242, 255), 1)
    # 剑身斜向
    c.line(5, 10, 12, 3, SPIRIT_BLUE, 2)
    c.line(6, 9, 13, 2, WHITE, 1)
    c.px(13, 2, WHITE)
    # 翼形护手
    c.line(4, 8, 8, 12, GOLD, 2)
    c.px(3, 7, GOLD)
    c.px(9, 13, GOLD)
    # 剑柄与玉坠
    c.line(3, 12, 5, 10, INK, 2)
    c.px(2, 12, CYAN)
    c.px(3, 13, WHITE)
    return c


def _draw_ba_gua_lu() -> Canvas:
    """八卦炉：三足青铜宝炉，金环耳，炉心赤金丹火。"""
    c = Canvas(FRAME, FRAME)
    bronze = (164, 112, 62, 255)
    bronze_hi = (224, 168, 92, 255)
    # 双耳
    c.rect(2, 6, 2, 3, GOLD)
    c.rect(12, 6, 2, 3, GOLD)
    # 炉身与盖沿
    c.rect(4, 4, 8, 2, GOLD)
    c.blob([(4, 6), (12, 6), (13, 10), (11, 12), (5, 12), (3, 10)], bronze)
    c.rect(5, 6, 3, 5, bronze_hi)
    # 炉腹太极八卦纹/丹火
    c.rect(6, 7, 4, 3, INK)
    c.px(7, 8, RED)
    c.px(8, 8, (255, 224, 104, 255))
    c.px(8, 7, WHITE)
    # 三足
    c.rect(4, 12, 2, 2, bronze)
    c.rect(7, 12, 2, 2, bronze_hi)
    c.rect(10, 12, 2, 2, bronze)
    return c


def _draw_ding_feng_zhu() -> Canvas:
    """定风珠：碧青风灵宝珠，外绕两道流风金青弧带。"""
    c = Canvas(FRAME, FRAME)
    # 流风环带
    c.ellipse(8, 8, 5.8, 3.0, (148, 226, 238, 255))
    c.ellipse(8, 8, 4.6, 1.8, (46, 86, 118, 255))
    # 宝珠本体
    c.ellipse(8, 8, 3.8, 3.8, CYAN)
    c.ellipse(7, 7, 2.2, 2.2, (196, 246, 255, 255))
    c.px(6, 6, WHITE)
    c.px(7, 6, WHITE)
    # 底部流风尾
    c.hline(4, 11, 12, GOLD)
    c.px(3, 11, WHITE)
    c.px(12, 11, WHITE)
    return c


def _draw_kun_xian_sheng() -> Canvas:
    """捆仙绳：盘绕赤金仙索，双端带金结流苏。"""
    c = Canvas(FRAME, FRAME)
    rope = (224, 178, 72, 255)
    rope_d = (164, 106, 38, 255)
    # 上下盘环
    c.ellipse(8, 6.2, 4.6, 2.6, rope)
    c.ellipse(8, 6.2, 2.4, 1.2, (62, 42, 28, 255))
    c.ellipse(8, 9.6, 4.8, 2.8, rope_d)
    c.ellipse(8, 9.6, 2.6, 1.2, (62, 42, 28, 255))
    # 绳纹高光
    c.hline(5, 10, 4, WHITE)
    c.hline(4, 11, 8, rope)
    # 绳结与垂尾
    c.rect(7, 7, 2, 3, RED)
    c.line(10, 11, 12, 13, rope, 2)
    c.px(12, 13, GOLD)
    c.line(6, 11, 4, 13, rope, 1)
    c.px(3, 13, RED)
    return c


def _draw_xuan_tie_ta() -> Canvas:
    """玄铁塔：五层镇魔重塔，玄铁暗银配幽金符文灯火。"""
    c = Canvas(FRAME, FRAME)
    # 塔尖宝珠
    c.vline(7, 2, 3, GOLD)
    c.px(8, 2, WHITE)
    c.px(8, 3, GOLD)
    # 上层塔身与飞檐
    c.rect(6, 4, 4, 2, IRON_HI)
    c.hline(4, 11, 5, IRON)
    c.px(4, 4, IRON_HI)
    c.px(11, 4, IRON_HI)
    # 中层塔身与飞檐
    c.rect(5, 6, 6, 3, IRON)
    c.rect(6, 6, 2, 3, IRON_HI)
    c.hline(3, 12, 8, IRON)
    c.px(3, 7, IRON_HI)
    c.px(12, 7, IRON_HI)
    # 下层塔身与飞檐
    c.rect(4, 9, 8, 4, IRON)
    c.rect(5, 9, 2, 4, IRON_HI)
    c.hline(2, 13, 12, INK)
    c.hline(3, 12, 13, IRON)
    # 塔窗金光
    c.px(7, 6, GOLD)
    c.px(8, 6, GOLD)
    c.rect(7, 10, 2, 2, GOLD)
    c.px(7, 10, WHITE)
    # 侧缘暗纹
    c.px(10, 10, INK)
    c.px(10, 11, INK)
    return c


def _draw_zhao_yao_hu() -> Canvas:
    """照妖葫：双肚金纹灵葫，系红绳塞子，腹心映紫金妖眼灵光。"""
    c = Canvas(FRAME, FRAME)
    # 葫芦塞子与红绳
    c.rect(7, 2, 2, 2, RED)
    c.px(6, 3, GOLD)
    c.px(9, 3, GOLD)
    # 上肚
    c.ellipse(7.5, 5.5, 2.5, 2.1, GOURD_GOLD)
    c.px(6, 5, WHITE)
    # 腰系红绳
    c.hline(5, 10, 7, RED)
    c.line(10, 7, 12, 9, RED, 1)
    c.px(12, 10, GOLD)
    # 下肚
    c.ellipse(7.5, 10.8, 4.1, 3.6, GOURD_GOLD)
    c.ellipse(9.0, 11.4, 2.0, 2.2, GOURD_DARK)
    # 照妖符镜/灵光
    c.ellipse(7.2, 10.5, 1.8, 1.8, PURPLE)
    c.px(7, 10, WHITE)
    c.px(6, 9, WHITE)
    c.px(8, 11, CYAN)
    return c


SHARED_WITH_ITEMS = {"ba_jiao_shan"}


def draw_icon(artifact_id: str) -> Canvas:
    if artifact_id == "fei_jian":
        return _draw_fei_jian()
    if artifact_id == "xuan_tie_ta":
        return _draw_xuan_tie_ta()
    if artifact_id == "zhao_yao_hu":
        return _draw_zhao_yao_hu()
    if artifact_id == "ba_gua_lu":
        return _draw_ba_gua_lu()
    if artifact_id == "ding_feng_zhu":
        return _draw_ding_feng_zhu()
    if artifact_id == "kun_xian_sheng":
        return _draw_kun_xian_sheng()
    if artifact_id in SHARED_WITH_ITEMS:
        return draw_item_icon(artifact_id)
    raise KeyError(f"未覆盖的法宝图标: {artifact_id}")


def render(artifact_id: str):
    c = draw_icon(artifact_id)
    for _ in range(3):
        c.seal_holes(2)
        solid = c.a[..., 3] > 0
        thin = thin_cavities(solid | outline_ring(solid), 2)
        if not thin:
            break
        for comp in thin:
            fill_region(c, comp)
    return finish(c, OUTLINE, light=1.06, dark=0.88, bottom=0.92)


def artifact_ids() -> list[str]:
    with open(os.path.join(ROOT, "data", "artifacts.json"), encoding="utf-8") as f:
        return sorted(row["id"] for row in json.load(f))


def iter_assets() -> list[dict]:
    ids = artifact_ids()
    return [{"group": "artifacts", "frame": (FRAME, FRAME), "anchor": (8, 15),
             "air_ok": set(ids),
             "states": {aid: [render(aid)] for aid in ids}}]


def main():
    ids = artifact_ids()
    images = [render(aid) for aid in ids]
    os.makedirs(OUT_DIR, exist_ok=True)
    entries = {}
    for i, (aid, img) in enumerate(zip(ids, images)):
        save_png(img, os.path.join(OUT_DIR, f"artifact_{aid}.png"))
        entries[aid] = {"col": i % COLS, "row": i // COLS, "shared_item": aid in SHARED_WITH_ITEMS}
    atlas = sheet(images, FRAME, FRAME, COLS)
    save_png(atlas, os.path.join(OUT_DIR, "artifact_sheet.png"))
    manifest = {
        "generator": "tools/pixelart/artifact_sprites.py",
        "frame_size": FRAME,
        "sheet": "artifact_sheet.png",
        "sheet_cols": COLS,
        "sheet_rows": (len(ids) + COLS - 1) // COLS,
        "artifacts": entries,
    }
    with open(os.path.join(OUT_DIR, "manifest.json"), "w", encoding="utf-8") as f:
        json.dump(manifest, f, ensure_ascii=False, indent=2, sort_keys=True)
        f.write("\n")
    os.makedirs(PREVIEW_DIR, exist_ok=True)
    save_png(preview(atlas, scale=8, fw=FRAME, fh=FRAME), os.path.join(PREVIEW_DIR, "artifact_preview.png"))
    print(f"[pixelart] {len(ids)} 法宝图标 → {os.path.relpath(OUT_DIR, ROOT)}")


if __name__ == "__main__":
    main()
