"""环境/渡劫循环 FX：7 类 38 帧 32×32——岩浆/极寒/弱水/罡风/雷警/落雷/三灾护体。

所有帧确定性绘制，无随机、时间戳或抗锯齿；区域层按 manifest 切帧并平铺。
"""

from __future__ import annotations

import json
import os
import sys

from PIL import Image

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

from pixel_lib import Canvas, preview, save_png, sheet  # noqa: E402

FRAME = 32
ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
OUT_DIR = os.path.join(ROOT, "assets", "textures", "environment")
PREVIEW_DIR = os.path.join(ROOT, "docs", "art")
EFFECTS = {
    "fire": (6, 10),
    "cold": (6, 8),
    "water": (6, 8),
    "wind": (6, 12),
    "thunder_warn": (4, 10),
    "thunder_strike": (4, 20),
    "tribulation": (6, 12),
}


def draw(effect: str, phase: int) -> Canvas:
    c = Canvas(FRAME, FRAME)
    if effect == "fire":
        c.rect(0, 25, 32, 7, (102, 29, 25, 205))
        c.hline(0, 31, 26, (220, 70, 29, 230))
        for j in range(5):
            x = 3 + j * 6
            h = 7 + (j * 3 + phase * 2) % 8
            sway = (j + phase) % 3 - 1
            c.blob([(x - 2, 27), (x + sway, 27 - h), (x + 3, 27)], (235, 82 + j * 7, 30, 225))
            c.line(x, 25, x + sway, 29 - h, (255, 205, 78, 240))
        for j in range(3):
            c.px(5 + j * 10 + (phase % 2), 5 + (j * 5 + phase * 2) % 15, (255, 181, 62, 190))
    elif effect == "cold":
        for j in range(4):
            y = 5 + j * 7 + (phase + j) % 2
            x = 2 + (j * 8 + phase * 2) % 14
            c.hline(x, min(29, x + 12), y, (137, 197, 229, 65 + j * 12))
        for j in range(6):
            x = 2 + (j * 7 + phase * 2) % 28
            y = 2 + (j * 11 + phase * 3) % 28
            color = (218, 244, 255, 185 if j % 2 else 235)
            c.px(x, y, color)
            if j % 2 == 0:
                c.px(x - 1, y, color)
                c.px(x + 1, y, color)
                c.px(x, y - 1, color)
                c.px(x, y + 1, color)
    elif effect == "water":
        c.rect(0, 0, 32, 32, (13, 43, 68, 155))
        for j in range(4):
            y = 4 + j * 8
            shift = (phase + j * 2) % 6
            for x in range(-6 + shift, 32, 12):
                c.hline(x, x + 5, y, (70, 145, 177, 185))
                c.px(x + 2, y - 1, (145, 211, 218, 210))
        for j in range(3):
            x = 5 + j * 10
            y = 27 - (phase * 3 + j * 7) % 24
            c.px(x, y, (158, 216, 222, 175))
            c.px(x + 1, y - 1, (158, 216, 222, 110))
    elif effect == "wind":
        for j in range(4):
            y = 4 + j * 8 + (phase + j) % 2
            x = 2 + (phase * 3 + j * 7) % 15
            length = 8 + (j + phase) % 3 * 3
            c.hline(x, min(29, x + length), y, (152, 216, 225, 145 + j * 20))
            c.px(min(29, x + length + 1), y - 1, (222, 247, 239, 210))
            if j % 2 == 0:
                c.hline(x + 3, min(29, x + length - 2), y + 1, (105, 174, 198, 100))
    elif effect == "thunder_warn":
        for y in range(2 + phase % 2, 25, 6):
            c.vline(16, y, y + 2, (244, 214, 91, 105))
        r = 8 + phase % 2
        c.ellipse(16, 26, r, 3.0, (239, 196, 69, 165))
        c.ellipse(16, 26, r - 2, 1.5, (0, 0, 0, 0))
        c.hline(10, 22, 26, (255, 237, 149, 210))
        c.px(16, 23, (255, 250, 205, 235))
    elif effect == "thunder_strike":
        patterns = [
            [(16, 0), (12, 7), (18, 12), (13, 20), (17, 25), (16, 31)],
            [(16, 0), (19, 6), (13, 13), (18, 19), (12, 26), (16, 31)],
            [(16, 0), (14, 8), (19, 14), (12, 21), (18, 26), (16, 31)],
            [(16, 0), (18, 7), (12, 12), (17, 20), (14, 26), (16, 31)],
        ]
        pts = patterns[phase]
        for a, b in zip(pts, pts[1:]):
            c.line(a[0], a[1], b[0], b[1], (176, 133, 244, 210), 5)
            c.line(a[0], a[1], b[0], b[1], (255, 249, 194, 255), 1)
        branch = pts[2]
        c.line(branch[0], branch[1], branch[0] + (-7 if phase % 2 else 7), branch[1] + 5,
               (218, 193, 255, 220), 2)
        c.ellipse(16, 27, 11, 3, (208, 181, 255, 150))
        c.ellipse(16, 27, 7, 1.5, (0, 0, 0, 0))
    elif effect == "tribulation":
        # 阴火余烬 + 赑风弧 + 雷光：围绕角色的常驻三灾标识，不承担伤害。
        c.ellipse(16, 18, 13, 11, (139, 172, 215, 70))
        c.ellipse(16, 18, 11, 9, (0, 0, 0, 0))
        for j in range(5):
            x = 4 + (j * 7 + phase * 2) % 25
            y = 26 - (j * 5 + phase * 3) % 22
            c.px(x, y, (246, 113 + j * 12, 54, 205))
            if j % 2 == 0:
                c.px(x, y - 1, (255, 221, 116, 225))
        for j in range(2):
            y = 9 + j * 12 + (phase % 2)
            x = 3 + (phase * 3 + j * 9) % 10
            c.hline(x, x + 10, y, (155, 215, 225, 145))
        c.line(24, 5 + phase % 3, 21, 10 + phase % 3, (239, 224, 255, 220), 2)
    return c


def render(effect: str, phase: int) -> Image.Image:
    return Image.fromarray(draw(effect, phase).a, mode="RGBA")


def main():
    os.makedirs(OUT_DIR, exist_ok=True)
    rows = []
    meta = {}
    total = 0
    for row, (name, (count, fps)) in enumerate(EFFECTS.items()):
        frames = [render(name, i) for i in range(count)]
        assert all(frames[i].tobytes() != frames[(i + 1) % count].tobytes() for i in range(count)), name
        assert render(name, 0).tobytes() == frames[0].tobytes(), f"非确定性: {name}"
        for i, img in enumerate(frames):
            save_png(img, os.path.join(OUT_DIR, f"env_{name}_{i:02d}.png"))
        rows.append(sheet(frames, FRAME, FRAME, 6))
        meta[name] = {"row": row, "count": count, "fps": fps, "loop": True}
        total += count
    atlas = sheet(rows, FRAME * 6, FRAME, 1)
    save_png(atlas, os.path.join(OUT_DIR, "environment_sheet.png"))
    manifest = {"generator": "tools/pixelart/environment_sprites.py", "frame_size": FRAME,
                "sheet": "environment_sheet.png", "sheet_cols": 6, "effects": meta}
    with open(os.path.join(OUT_DIR, "manifest.json"), "w", encoding="utf-8") as f:
        json.dump(manifest, f, ensure_ascii=False, indent=2, sort_keys=True)
        f.write("\n")
    os.makedirs(PREVIEW_DIR, exist_ok=True)
    save_png(preview(atlas, scale=6, fw=FRAME, fh=FRAME), os.path.join(PREVIEW_DIR, "environment_preview.png"))
    print(f"[pixelart] {len(EFFECTS)} 类环境/渡劫 FX / {total} 帧 → assets/textures/environment")


if __name__ == "__main__":
    main()
