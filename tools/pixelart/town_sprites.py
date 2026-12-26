"""城镇与过渡带静态素材：4 类 PNG，确定性生成，无交互逻辑。"""

from __future__ import annotations

import json
import os
import sys

from PIL import Image

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

from pixel_lib import Canvas, finish, preview, save_png  # noqa: E402

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
OUT_DIR = os.path.join(ROOT, "assets", "textures", "town")
PREVIEW_DIR = os.path.join(ROOT, "docs", "art")
OUTLINE = (29, 29, 40, 255)
WALL = (205, 190, 158, 255)
WALL_D = (135, 118, 94, 255)
ROOF = (157, 75, 61, 255)
ROOF_D = (94, 52, 49, 255)
WOOD = (105, 72, 49, 255)
LEAF = (72, 126, 82, 255)
LEAF_D = (44, 83, 63, 255)
GOLD = (238, 190, 91, 255)
STONE = (133, 128, 119, 255)
STONE_D = (86, 85, 83, 255)
SPECS = {
    "house": (64, 64, (32, 60)),
    "tree": (48, 64, (24, 60)),
    "lantern": (24, 48, (12, 44)),
    "road": (64, 16, (32, 11)),
}


def draw(kind: str) -> Canvas:
    w, h, _ = SPECS[kind]
    c = Canvas(w, h)
    if kind == "house":
        c.rect(45, 15, 6, 17, WALL_D)  # 烟囱
        c.rect(9, 30, 46, 30, WALL)
        c.rect(9, 54, 46, 6, WALL_D)
        c.blob([(5, 31), (31, 11), (59, 31)], ROOF)
        c.blob([(9, 29), (31, 15), (53, 29)], ROOF_D)
        c.rect(6, 29, 52, 4, ROOF)
        c.rect(27, 42, 11, 18, WOOD)
        c.px(35, 51, GOLD)
        for x in (14, 43):
            c.rect(x, 37, 8, 9, WALL_D)
            c.rect(x + 1, 38, 6, 7, (102, 158, 169, 255))
            c.vline(x + 4, 38, 44, WALL)
            c.hline(x + 1, x + 6, 41, WALL)
        c.rect(14, 57, 36, 3, STONE_D)
    elif kind == "tree":
        c.rect(21, 35, 7, 25, WOOD)
        c.rect(24, 39, 4, 20, WALL_D)
        c.blob([(23, 5), (9, 27), (15, 29), (6, 43), (20, 46), (24, 43), (29, 46), (42, 43), (33, 29), (39, 27)], LEAF_D)
        c.blob([(23, 8), (13, 26), (20, 25), (12, 38), (24, 42), (35, 38), (28, 26), (34, 26)], LEAF)
        c.blob([(19, 15), (14, 25), (22, 23), (27, 15)], (105, 157, 95, 255))
        c.rect(17, 58, 15, 2, STONE_D)
    elif kind == "lantern":
        c.rect(10, 18, 4, 26, WOOD)
        c.rect(6, 42, 12, 2, STONE_D)
        c.rect(7, 8, 10, 12, ROOF_D)
        c.rect(9, 10, 6, 8, GOLD)
        c.rect(5, 6, 14, 3, ROOF)
        c.rect(6, 19, 12, 2, ROOF_D)
        c.px(10, 12, (255, 232, 156, 255))
        c.px(13, 15, (255, 232, 156, 255))
        c.hline(4, 19, 5, WOOD)
    elif kind == "road":
        c.blob([(3, 7), (13, 4), (24, 6), (22, 10), (8, 11)], STONE)
        c.blob([(28, 5), (41, 3), (49, 6), (45, 10), (30, 10)], STONE_D)
        c.blob([(48, 7), (58, 5), (62, 8), (58, 11), (47, 11)], STONE)
        c.hline(10, 19, 5, (166, 155, 134, 255))
        c.hline(34, 41, 4, (166, 155, 134, 255))
    return c


def render(kind: str):
    c = draw(kind)
    c.seal_holes(2)
    return finish(c, OUTLINE, light=1.06, dark=0.88, bottom=0.90)


def iter_assets() -> list[dict]:
    return [{"group": kind, "frame": (w, h), "anchor": anchor, "air_ok": set(),
             "states": {"idle": [render(kind)]}}
            for kind, (w, h, anchor) in SPECS.items()]


def main():
    os.makedirs(OUT_DIR, exist_ok=True)
    meta = {}
    thumbs = []
    for kind, (w, h, anchor) in SPECS.items():
        img = render(kind)
        save_png(img, os.path.join(OUT_DIR, f"{kind}.png"))
        meta[kind] = {"texture": f"{kind}.png", "size": [w, h], "anchor": list(anchor)}
        thumb = Image.new("RGBA", (64, 64), (0, 0, 0, 0))
        thumb.paste(img, ((64 - w) // 2, 62 - anchor[1]), img)
        thumbs.append(thumb)
    atlas = Image.new("RGBA", (64 * len(thumbs), 64), (0, 0, 0, 0))
    for i, img in enumerate(thumbs):
        atlas.paste(img, (i * 64, 0), img)
    manifest = {"generator": "tools/pixelart/town_sprites.py", "sprites": meta}
    with open(os.path.join(OUT_DIR, "manifest.json"), "w", encoding="utf-8") as f:
        json.dump(manifest, f, ensure_ascii=False, indent=2, sort_keys=True)
        f.write("\n")
    os.makedirs(PREVIEW_DIR, exist_ok=True)
    save_png(preview(atlas, scale=4, fw=64, fh=64), os.path.join(PREVIEW_DIR, "town_preview.png"))
    print(f"[pixelart] {len(SPECS)} 类城镇素材 → {os.path.relpath(OUT_DIR, ROOT)}")


if __name__ == "__main__":
    main()
