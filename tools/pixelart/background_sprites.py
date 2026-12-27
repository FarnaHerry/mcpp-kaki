"""分层远景背景：12 套 480×270 真像素场景，天空/远山/近景三层视差。

同时保留原合成图 bg_*.png 作为预览与运行期回退；全部确定性生成，无外部素材。
"""

from __future__ import annotations

import json
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

from pixel_lib import Canvas, mix, save_png, sheet  # noqa: E402

W, H = 480, 270
ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
OUT_DIR = os.path.join(ROOT, "assets", "textures", "backgrounds")
PREVIEW_DIR = os.path.join(ROOT, "docs", "art")

STYLES = ["dongsheng", "xiniuhe", "nanzhanbu", "beijulu", "tianjie", "difu",
          "yunhai", "dongtian", "cave", "water", "fire", "palace",
          "blood_sea", "xiuluo", "doushuai", "penglai", "leichi"]

SKY = {
    "dongsheng": ((45, 43, 75, 255), (191, 116, 112, 255)),
    "xiniuhe": ((92, 45, 54, 255), (220, 133, 77, 255)),
    "nanzhanbu": ((78, 128, 161, 255), (210, 189, 145, 255)),
    "beijulu": ((23, 38, 74, 255), (91, 139, 161, 255)),
    "tianjie": ((105, 144, 179, 255), (237, 214, 157, 255)),
    "difu": ((20, 18, 35, 255), (58, 65, 64, 255)),
    "yunhai": ((51, 91, 137, 255), (160, 200, 213, 255)),
    "dongtian": ((37, 67, 78, 255), (122, 178, 162, 255)),
    "cave": ((19, 21, 33, 255), (52, 57, 70, 255)),
    "water": ((12, 38, 67, 255), (35, 100, 119, 255)),
    "fire": ((44, 24, 34, 255), (131, 53, 39, 255)),
    "palace": ((76, 83, 118, 255), (207, 181, 145, 255)),
    "blood_sea": ((16, 7, 14, 255), (96, 22, 32, 255)),
    "xiuluo": ((24, 8, 14, 255), (112, 34, 24, 255)),
    "doushuai": ((28, 18, 46, 255), (104, 48, 36, 255)),
    "penglai": ((28, 78, 128, 255), (236, 156, 134, 255)),
    "leichi": ((18, 10, 38, 255), (76, 38, 118, 255)),
}


def _gradient(c: Canvas, top, bottom):
    for y in range(H):
        c.hline(0, W - 1, y, mix(top, bottom, y / (H - 1)))


def _mountains(c: Canvas, y: int, color, seed: int, height: int):
    pts = [(0, H), (0, y)]
    for i in range(13):
        x = i * 40
        peak = y - ((i * 17 + seed * 13) % height)
        pts.extend([(x, y), (x + 20, peak)])
    pts.extend([(W, y), (W, H)])
    c.blob(pts, color)


def _cloud(c: Canvas, x: int, y: int, color, scale=1):
    for dx, dy, rx, ry in ((0, 0, 22, 6), (18, -4, 18, 8), (38, 1, 24, 6), (15, 4, 34, 5)):
        c.ellipse(x + dx * scale, y + dy * scale, rx * scale, ry * scale, color)


def _stars(c: Canvas, color, count=34):
    for i in range(count):
        c.px((i * 73 + 19) % W, (i * 31 + 7) % 125, color)


def _dither_ellipse(c: Canvas, cx: float, cy: float, rx: float, ry: float, color, parity=0):
    import math
    if rx <= 0 or ry <= 0:
        return
    x0 = max(0, int(math.floor(cx - rx)))
    x1 = min(W - 1, int(math.ceil(cx + rx)))
    y0 = max(0, int(math.floor(cy - ry)))
    y1 = min(H - 1, int(math.ceil(cy + ry)))
    for y in range(y0, y1 + 1):
        ny = (y + 0.5 - cy) / ry
        ny2 = ny * ny
        for x in range(x0, x1 + 1):
            if (x + y) % 2 != parity:
                continue
            nx = (x + 0.5 - cx) / rx
            if nx * nx + ny2 <= 1.0:
                c.px(x, y, color)


def _ring(c: Canvas, cx: float, cy: float, r_outer: float, r_inner: float, color):
    import math
    x0 = max(0, int(math.floor(cx - r_outer)))
    x1 = min(W - 1, int(math.ceil(cx + r_outer)))
    y0 = max(0, int(math.floor(cy - r_outer)))
    y1 = min(H - 1, int(math.ceil(cy + r_outer)))
    ro2, ri2 = r_outer * r_outer, r_inner * r_inner
    for y in range(y0, y1 + 1):
        dy = y + 0.5 - cy
        dy2 = dy * dy
        for x in range(x0, x1 + 1):
            dx = x + 0.5 - cx
            d2 = dx * dx + dy2
            if ri2 <= d2 <= ro2:
                c.px(x, y, color)


def _ridge(c: Canvas, peaks, color, rim=None, rim_dir: int = -1, rim_w: int = 2):
    """Sharp jagged piecewise-linear ridge across x=0..W-1 (peaks sorted by x)."""
    for i in range(len(peaks) - 1):
        x0, y0 = peaks[i]
        x1, y1 = peaks[i + 1]
        if x1 <= x0:
            continue
        slope_up = y1 < y0
        for x in range(max(0, x0), min(W, x1 + 1)):
            t = (x - x0) / (x1 - x0)
            y = int(round(y0 + (y1 - y0) * t))
            c.vline(x, y, H - 1, color)
            if rim is not None and ((rim_dir < 0 and slope_up) or (rim_dir > 0 and not slope_up)):
                c.vline(x, y, min(H - 1, y + rim_w - 1), rim)


def _dither_band(c: Canvas, y0: int, y1: int, color, period: int = 120, amp: int = 4, phase: int = 0):
    import math
    for x in range(W):
        off = int(round(math.sin((x + phase) * 2.0 * math.pi / period) * amp))
        top = y0 + off
        bot = y1 + off
        span = max(1, bot - top)
        for y in range(max(0, top), min(H, bot + 1)):
            edge = min(y - top, bot - y)
            if edge >= 3 or (edge >= 1 and (x + y) % 2 == 0) or (edge == 0 and (x % 4 == 0) and (y % 2 == 0)):
                c.px(x, y, color)


def _swirl_cloud(c: Canvas, x: int, y: int, body, rim, flip: int = 1):
    # Stylized auspicious ember cloud (祥云) with glowing underside rim
    for dx, dy, rx, ry in ((0, 0, 26, 7), (20, -6, 18, 8), (40, -1, 22, 6), (16, 4, 34, 5)):
        c.ellipse(x + dx * flip, y + dy, rx, ry, body)
    c.ellipse(x + 12 * flip, y + 7, 32, 3, rim)
    c.ellipse(x - 10 * flip, y + 4, 14, 3, rim)
    # Tight curl spiral on leading edge
    sx = x - 24 * flip
    c.ellipse(sx, y - 3, 7, 6, rim)
    c.ellipse(sx + flip, y - 3, 4, 3, body)
    c.px(sx, y - 2, rim)


def _spire(c: Canvas, cx: int, base_y: int, top_y: int, half_w: int, body, rim, rim_side: int = 1, lean: int = 0):
    """Sharp jagged obsidian/bone reef spire tapering to a needle tip."""
    span = max(1, base_y - top_y)
    for y in range(max(0, top_y), min(H, base_y + 1)):
        t = (y - top_y) / span
        curve = t ** 1.65
        center = cx + lean * (1.0 - t)
        if y <= top_y + 3:
            hw = 0
        else:
            hw = int(round(half_w * curve))
            if t > 0.25 and (y % 9 in (0, 1)):
                hw += 1
        x0 = int(round(center - hw))
        x1 = int(round(center + hw))
        c.hline(x0, x1, y, body)
        if rim is not None and hw >= 1:
            rw = 1 if t < 0.6 else 2
            if rim_side < 0:
                c.hline(x0, min(x1, x0 + rw - 1), y, rim)
            else:
                c.hline(max(x0, x1 - rw + 1), x1, y, rim)


def _stone_arch(c: Canvas, cx: int, base_y: int, half_w: int, top_y: int,
                inner_half: int, spring_y: int, body, rim, broken: bool = False):
    """Monumental vaulted stone arch with genuine curved semicircular opening."""
    arch_r = max(1, inner_half)
    for y in range(top_y, base_y + 1):
        for x in range(cx - half_w, cx + half_w + 1):
            dx = x - cx
            # Inside curved arch opening (below spring line is straight jamb, above is rounded vault)
            if y >= spring_y:
                if abs(dx) < arch_r:
                    continue
            else:
                dy = spring_y - y
                if dx * dx + dy * dy < arch_r * arch_r:
                    continue
            # Slight pointed/stepped outer crown profile
            if y < top_y + 8 and abs(dx) > half_w - (top_y + 8 - y) * 2:
                continue
            if broken:
                # Cracked collapse carving away upper right arch span
                cut = top_y + (x - (cx - 12)) * 0.85
                if x > cx - 8 and y < cut + ((x * 5) % 5):
                    continue
                if x > cx + inner_half - 2 and y < spring_y - 4 + ((x * 7) % 11):
                    continue
            c.px(x, y, body)
    # Warm rim highlights along inner curve and outer edges
    for x in range(cx - half_w, cx + half_w + 1):
        dx = x - cx
        if broken and x > cx - 8:
            break
        if abs(dx) <= half_w - 16:
            c.px(x, top_y, rim)
    c.vline(cx - inner_half, spring_y, base_y, rim)
    if not broken:
        c.vline(cx + inner_half, spring_y, base_y, rim)
    # Rim along underside curve of vault
    import math
    for deg in range(180, -1, -3):
        if broken and deg < 105:
            break
        rad = math.radians(deg)
        rx = int(round(cx + math.cos(rad) * arch_r))
        ry = int(round(spring_y - math.sin(rad) * arch_r))
        if top_y <= ry <= spring_y:
            c.px(rx, ry, rim)


def _war_banner(c: Canvas, x: int, top_y: int, length: int, pole_col, cloth_col, cloth_hi, trim_col, sway: int = 1):
    # Spear finial & pole
    c.vline(x, top_y - 10, 214, pole_col)
    c.line(x - 1, top_y - 6, x, top_y - 14, trim_col, 1)
    c.line(x + 1, top_y - 6, x, top_y - 14, trim_col, 1)
    c.hline(x - 9, x + 9, top_y, trim_col)
    # Fluttering banner cloth with forked tail
    for dy in range(length):
        t = dy / max(1, length - 1)
        off = int(round((t * t) * 5 * sway))
        bx = x + off
        hw = 7 if t < 0.75 else max(2, int(round(7 - (t - 0.75) * 8)))
        if t > 0.78:
            # Split twin pennant tails
            gap = int(round((t - 0.78) * 14)) + 1
            c.hline(bx - hw, bx - gap, top_y + 2 + dy, cloth_col)
            c.hline(bx + gap, bx + hw, top_y + 2 + dy, cloth_col)
            c.px(bx - hw, top_y + 2 + dy, trim_col)
            c.px(bx + hw, top_y + 2 + dy, trim_col)
        else:
            c.hline(bx - hw, bx + hw, top_y + 2 + dy, cloth_col)
            c.hline(bx - hw + 2, bx, top_y + 2 + dy, cloth_hi)
            c.px(bx - hw, top_y + 2 + dy, trim_col)
            c.px(bx + hw, top_y + 2 + dy, trim_col)
            if 0.25 < t < 0.45 and abs(dy % 6) < 2:
                c.hline(bx - 2, bx + 2, top_y + 2 + dy, trim_col)


def _floating_island(c: Canvas, cx: int, deck_y: int, half_w: int, depth: int,
                     peak_h: int, sun_side: int = 1, waterfall: bool = False):
    """Emerald floating immortal island with tapered crag underside, lush jade crest & optional waterfall."""
    rock_dark = (28, 64, 72, 255)
    rock_mid = (46, 98, 98, 255)
    rock_lit = (92, 162, 144, 255)
    rock_gold = (196, 212, 156, 255)
    jade_dark = (32, 92, 82, 255)
    jade_mid = (54, 136, 108, 255)
    jade_hi = (118, 196, 148, 255)

    # Background emerald mountain peak behind the pavilion deck
    if peak_h > 0:
        px_off = -int(half_w * 0.22) * sun_side
        p_top = deck_y - peak_h
        for dy in range(peak_h + 2):
            t = dy / max(1, peak_h)
            w_l = int(round((half_w * 0.68) * (t ** 0.85)))
            w_r = int(round((half_w * 0.58) * (t ** 0.9)))
            x0 = cx + px_off - w_l
            x1 = cx + px_off + w_r
            y = p_top + dy
            c.hline(x0, x1, y, jade_dark)
            if sun_side > 0:
                c.hline(cx + px_off, x1, y, jade_mid)
                c.hline(max(cx + px_off, x1 - 2), x1, y, jade_hi)
            else:
                c.hline(x0, cx + px_off, y, jade_mid)
                c.hline(x0, min(cx + px_off, x0 + 2), y, jade_hi)

    # Hanging crag underside (main spire + 2 flanking sub-roots)
    spurs = [
        (cx, half_w, depth, 0),
        (cx - int(half_w * 0.52), max(6, int(half_w * 0.42)), int(depth * 0.66), -2),
        (cx + int(half_w * 0.50), max(6, int(half_w * 0.40)), int(depth * 0.62), 2),
    ]
    for scx, shw, sdep, lean in spurs:
        for dy in range(sdep + 1):
            t = 1.0 - (dy / max(1, sdep))
            hw = int(round(shw * (t ** 0.72)))
            if dy > 4 and (dy % 7 in (0, 1)):
                hw = max(0, hw - 1)
            if hw <= 0 and dy < sdep - 2:
                hw = 1
            center = int(round(scx + lean * (dy / max(1, sdep))))
            x0, x1 = center - hw, center + hw
            y = deck_y + dy
            c.hline(x0, x1, y, rock_dark)
            if hw >= 2:
                if sun_side > 0:
                    c.hline(center, x1, y, rock_mid)
                    c.hline(max(center, x1 - 2), x1, y, rock_lit)
                    if dy < int(sdep * 0.45):
                        c.px(x1, y, rock_gold)
                else:
                    c.hline(x0, center, y, rock_mid)
                    c.hline(x0, min(center, x0 + 2), y, rock_lit)
                    if dy < int(sdep * 0.45):
                        c.px(x0, y, rock_gold)

    # Lush emerald turf & foliage pads blanketing the island deck
    c.hline(cx - half_w - 2, cx + half_w + 2, deck_y, jade_mid)
    c.hline(cx - half_w - 1, cx + half_w + 1, deck_y - 1, jade_hi)
    c.hline(cx - half_w, cx + half_w, deck_y + 1, jade_dark)
    for ox, rx, ry in ((-int(half_w * 0.62), 11, 4), (int(half_w * 0.58), 10, 4), (-int(half_w * 0.25), 9, 3)):
        c.ellipse(cx + ox, deck_y - 1, rx, ry, jade_dark)
        c.ellipse(cx + ox + sun_side, deck_y - 2, max(3, rx - 2), max(2, ry - 1), jade_mid)
        c.hline(cx + ox - rx // 2, cx + ox + rx // 2, deck_y - ry, jade_hi)

    # Cascading silver-turquoise waterfall into cloud mist
    if waterfall:
        wx = cx + int(half_w * 0.24)
        wf_end = deck_y + depth + 8
        for y in range(deck_y + 1, min(H - 1, wf_end)):
            w = 2 if (y - deck_y) < depth // 2 else 1
            c.hline(wx, wx + w, y, (176, 236, 230, 255))
            if (y + wx) % 3 == 0:
                c.px(wx + w, y, (242, 252, 246, 255))
        _dither_ellipse(c, wx + 1, wf_end, 12, 5, (214, 242, 236, 255), parity=0)
        c.ellipse(wx + 1, wf_end - 1, 7, 3, (238, 248, 242, 255))


def _immortal_pavilion(c: Canvas, cx: int, base_y: int, tiers: int = 2, scale: int = 1):
    """Tiered xianxia immortal pavilion silhouette with upturned flying eaves & warm golden lantern light."""
    wall_col = (34, 68, 74, 255)
    roof_col = (24, 54, 62, 255)
    roof_hi = (128, 198, 172, 255)
    gold_col = (250, 214, 126, 255)
    y = base_y
    # Stone terrace base
    bw = 14 * scale
    c.rect(cx - bw, y - 3, bw * 2 + 1, 3, (64, 112, 110, 255))
    c.hline(cx - bw, cx + bw, y - 3, roof_hi)
    y -= 3
    for t in range(tiers):
        tw = max(5, (11 - t * 3) * scale)
        th = max(5, (7 - t * 2) * scale)
        # Pillars & warm lit window core
        c.rect(cx - tw + 2, y - th, (tw - 2) * 2 + 1, th, wall_col)
        c.rect(cx - 2 * scale, y - th + 2, 4 * scale + 1, max(2, th - 3), (218, 158, 92, 255))
        c.rect(cx - 1 * scale, y - th + 2, 2 * scale + 1, max(2, th - 3), gold_col)
        # Sweeping roof + upturned flying eaves (飞檐)
        ry = y - th
        ew = tw + 5 * scale
        c.blob([(cx - ew, ry), (cx, ry - 5 * scale - 1), (cx + ew, ry)], roof_col)
        c.hline(cx - ew - 1, cx + ew + 1, ry, roof_col)
        # Upturned eave tips
        for side in (-1, 1):
            ex = cx + side * (ew + 1)
            c.px(ex, ry - 1, roof_col)
            c.px(ex + side, ry - 2, roof_hi)
            c.px(ex, ry - 2, roof_hi)
        c.line(cx, ry - 5 * scale - 1, cx + ew, ry, roof_hi, 1)
        y = ry - 4 * scale
    # Golden finial spire
    c.vline(cx, y - 4, y, gold_col)
    c.px(cx, y - 5, (255, 244, 196, 255))


def _crane(c: Canvas, x: int, y: int, flip: int = 1, wing_up: bool = True):
    """Crisp pixel-art white immortal crane soaring across the dawn sky."""
    white = (252, 248, 240, 255)
    shade_w = (212, 224, 224, 255)
    tip = (36, 54, 66, 255)
    crown = (232, 96, 84, 255)
    # Slender body & trailing legs
    c.hline(x - 3 * flip, x + 3 * flip, y, white)
    c.hline(x - 6 * flip, x - 4 * flip, y + 1, shade_w)
    # Outstretched neck & head facing `flip`
    c.line(x + 3 * flip, y, x + 6 * flip, y - 2, white, 1)
    c.px(x + 6 * flip, y - 3, crown)
    c.px(x + 7 * flip, y - 2, (238, 196, 118, 255))
    # Graceful wings
    if wing_up:
        c.line(x, y - 1, x - 3 * flip, y - 6, white, 1)
        c.line(x - 1 * flip, y - 1, x - 5 * flip, y - 5, shade_w, 1)
        c.px(x - 4 * flip, y - 7, tip)
        c.px(x - 6 * flip, y - 6, tip)
        c.line(x + 1 * flip, y, x + 2 * flip, y - 4, white, 1)
        c.px(x + 2 * flip, y - 5, tip)
    else:
        c.line(x, y, x - 4 * flip, y + 4, white, 1)
        c.line(x + 1 * flip, y - 1, x - 2 * flip, y - 4, shade_w, 1)
        c.px(x - 5 * flip, y + 5, tip)
        c.px(x - 3 * flip, y - 5, tip)


def _jade_sea_rock(c: Canvas, cx: int, base_y: int, top_y: int, half_w: int, lit_side: int = 1):
    """Multi-tiered craggy emerald-jade sea rock cluster rising out of turquoise mist."""
    dark = (15, 44, 54, 255)
    mid_c = (32, 82, 88, 255)
    lit = (74, 152, 146, 255)
    rim = (158, 224, 206, 255)
    sub_spurs = [
        (cx, top_y, half_w),
        (cx - int(half_w * 0.58) * lit_side, min(base_y - 8, top_y + int((base_y - top_y) * 0.36)), max(6, int(half_w * 0.56))),
        (cx + int(half_w * 0.52) * lit_side, min(base_y - 6, top_y + int((base_y - top_y) * 0.48)), max(5, int(half_w * 0.48))),
    ]
    for scx, sty, shw in sub_spurs:
        span = max(1, base_y - sty)
        for y in range(sty, base_y + 1):
            t = (y - sty) / span
            step_j = 1 if ((y * 3 + scx) % 7 < 2 and t > 0.2) else 0
            hw_l = int(round(shw * (0.18 + 0.82 * (t ** 0.78)))) + step_j
            hw_r = int(round(shw * (0.16 + 0.84 * (t ** 0.74)))) + (1 - step_j if t > 0.35 else 0)
            x0, x1 = scx - hw_l, scx + hw_r
            c.hline(x0, x1, y, dark)
            if lit_side > 0:
                c.hline(scx - hw_l // 5, x1, y, mid_c)
                c.hline(max(scx, x1 - 3), x1, y, lit)
                if t < 0.78:
                    c.px(x1, y, rim)
            else:
                c.hline(x0, scx + hw_r // 5, y, mid_c)
                c.hline(x0, min(scx, x0 + 3), y, lit)
                if t < 0.78:
                    c.px(x0, y, rim)


def _pine_pad(c: Canvas, px: int, py: int, rx: int, ry: int, dir_x: int,
              pad_dark, pad_mid, pad_hi, pad_gold):
    """Organic flat-bottomed Chinese shanshui pine needle cluster (no transparent erase)."""
    for dy in range(-ry, 3):
        if dy <= 0:
            nt = abs(dy) / max(1, ry)
            hw = max(2, int(round(rx * ((1.0 - nt * nt) ** 0.5))))
        else:
            hw = max(2, rx - dy * 3)
        # Subtle organic cluster lobes
        lobe = ((dy + px) % 3) - 1
        x0, x1 = px - hw + min(0, lobe), px + hw + max(0, lobe)
        y = py + dy
        if dy >= 1:
            c.hline(x0, x1, y, pad_dark)
        elif dy >= -ry // 2:
            c.hline(x0, x1, y, pad_dark)
            if dir_x > 0:
                c.hline(px - hw // 3, x1 - 1, y, pad_mid)
            else:
                c.hline(x0 + 1, px + hw // 3, y, pad_mid)
        else:
            c.hline(x0, x1, y, pad_mid)
            c.hline(x0 + 2, x1 - 2, y, pad_hi)
            if dy == -ry and hw >= 4:
                if dir_x < 0:
                    c.hline(x0 + 2, px, y, pad_gold)
                else:
                    c.hline(px, x1 - 2, y, pad_gold)


def _gnarled_pine(c: Canvas, root_x: int, root_y: int, dir_x: int):
    """Gnarled cliffside immortal pine silhouette leaning out over the sea with layered cloud needle pads."""
    bark_dark = (20, 38, 44, 255)
    bark_rim = (124, 116, 96, 255)
    pad_dark = (16, 48, 50, 255)
    pad_mid = (36, 96, 86, 255)
    pad_hi = (98, 176, 146, 255)
    pad_gold = (212, 210, 144, 255)

    # Crooked leaning trunk & bough segments
    segs = [
        (root_x, root_y, root_x + 8 * dir_x, root_y - 22, 5),
        (root_x + 8 * dir_x, root_y - 22, root_x + 24 * dir_x, root_y - 38, 4),
        (root_x + 24 * dir_x, root_y - 38, root_x + 46 * dir_x, root_y - 44, 3),
        (root_x + 17 * dir_x, root_y - 32, root_x + 11 * dir_x, root_y - 54, 3),
        (root_x + 32 * dir_x, root_y - 41, root_x + 60 * dir_x, root_y - 36, 2),
    ]
    for x0, y0, x1, y1, th in segs:
        c.line(x0, y0, x1, y1, bark_dark, th)
        c.line(x0, y0 - 1, x1, y1 - 1, bark_rim, 1)

    # Layered organic pine needle boughs (back-to-front)
    pads = [
        (root_x + 5 * dir_x, root_y - 38, 14, 5),
        (root_x + 12 * dir_x, root_y - 57, 17, 5),
        (root_x + 28 * dir_x, root_y - 48, 20, 6),
        (root_x + 48 * dir_x, root_y - 46, 18, 5),
        (root_x + 62 * dir_x, root_y - 37, 14, 4),
    ]
    for px, py, rx, ry in pads:
        _pine_pad(c, px, py, rx, ry, dir_x, pad_dark, pad_mid, pad_hi, pad_gold)


def _lightning_bolt(c: Canvas, pts, core_col, mid_col, glow_col, branches=()):
    """Multi-pass crackling celestial lightning arc with outer glow, mid plasma & bright core."""
    for i in range(len(pts) - 1):
        x0, y0 = pts[i]
        x1, y1 = pts[i + 1]
        c.line(x0, y0, x1, y1, glow_col, 3)
    for bx0, by0, bx1, by1 in branches:
        c.line(bx0, by0, bx1, by1, glow_col, 2)
    for i in range(len(pts) - 1):
        x0, y0 = pts[i]
        x1, y1 = pts[i + 1]
        c.line(x0, y0, x1, y1, mid_col, 2)
    for i in range(len(pts) - 1):
        x0, y0 = pts[i]
        x1, y1 = pts[i + 1]
        c.line(x0, y0, x1, y1, core_col, 1)
    for bx0, by0, bx1, by1 in branches:
        c.line(bx0, by0, bx1, by1, mid_col, 1)
        c.px((bx0 + bx1) // 2, (by0 + by1) // 2, core_col)


def _thunder_obelisk(c: Canvas, cx: int, base_y: int, top_y: int, base_hw: int, top_hw: int, lit_side: int):
    """Towering tapered celestial obelisk carved with glowing golden & cyan thunder runes."""
    stone_dark = (26, 14, 48, 255)
    stone_mid = (46, 26, 82, 255)
    stone_lit = (76, 46, 128, 255)
    gold_trim = (206, 158, 74, 255)
    gold_hi = (250, 214, 108, 255)
    cyan_hi = (118, 232, 255, 255)

    apex_h = 14
    shaft_top = top_y + apex_h
    span = max(1, base_y - shaft_top)
    # Tapered stone shaft
    for y in range(shaft_top, base_y + 1):
        t = (y - shaft_top) / span
        hw = int(round(top_hw + (base_hw - top_hw) * t))
        x0, x1 = cx - hw, cx + hw
        c.hline(x0, x1, y, stone_dark)
        if lit_side > 0:
            c.hline(cx, x1, y, stone_mid)
            c.hline(max(cx, x1 - 2), x1, y, stone_lit)
            c.px(x1, y, gold_trim)
        else:
            c.hline(x0, cx, y, stone_mid)
            c.hline(x0, min(cx, x0 + 2), y, stone_lit)
            c.px(x0, y, gold_trim)

    # Pyramidion cap
    c.blob([(cx - top_hw - 1, shaft_top), (cx, top_y), (cx + top_hw + 1, shaft_top)], stone_mid)
    c.line(cx, top_y, cx + lit_side * (top_hw + 1), shaft_top, gold_hi, 1)
    c.hline(cx - top_hw - 2, cx + top_hw + 2, shaft_top, gold_trim)
    # Floating diamond lightning finial above pyramidion
    fy = top_y - 8
    c.blob([(cx, fy - 5), (cx + 3, fy), (cx, fy + 5), (cx - 3, fy)], cyan_hi)
    c.px(cx, fy, (255, 252, 224, 255))

    # Stepped pedestal collar
    c.rect(cx - base_hw - 3, base_y - 8, (base_hw + 3) * 2 + 1, 9, stone_dark)
    c.hline(cx - base_hw - 3, cx + base_hw + 3, base_y - 8, gold_trim)

    # Carved vertical squared thunder-rune glyphs (雷纹)
    c.vline(cx, shaft_top + 8, base_y - 14, (62, 38, 108, 255))
    for k, ry in enumerate(range(shaft_top + 14, base_y - 20, 22)):
        rcol = gold_hi if k % 2 == 0 else cyan_hi
        c.hline(cx - 4, cx + 4, ry, rcol)
        c.vline(cx - 4, ry, ry + 6, rcol)
        c.hline(cx - 4, cx + 2, ry + 6, rcol)
        c.vline(cx + 2, ry + 2, ry + 6, rcol)
        c.hline(cx - 1, cx + 2, ry + 2, rcol)
        c.vline(cx, ry + 7, min(base_y - 14, ry + 13), gold_trim)


def _crystal_pillar(c: Canvas, cx: int, top_y: int, bot_y: int, hw: int, lit_side: int):
    """Floating double-terminated violet crystal pillar with golden containment rings & electric core."""
    c_dark = (38, 18, 72, 255)
    c_mid = (78, 40, 138, 255)
    c_lit = (138, 84, 216, 255)
    c_spec = (206, 178, 255, 255)
    gold_dark = (128, 86, 34, 255)
    gold_mid = (214, 164, 68, 255)
    gold_hi = (252, 224, 132, 255)
    cyan_core = (146, 238, 255, 255)

    tip_h = 16
    s_top = top_y + tip_h
    s_bot = bot_y - tip_h
    # Top & bottom faceted crystal points
    for dy in range(tip_h):
        w = max(0, int(round(hw * ((dy + 1) / tip_h))))
        # Upper point
        yu = top_y + dy
        c.hline(cx - w, cx + w, yu, c_dark)
        c.hline(cx - w // 3, cx + w // 3, yu, c_mid)
        if lit_side > 0:
            c.hline(cx, cx + w, yu, c_lit)
            c.px(cx + w, yu, c_spec)
        else:
            c.hline(cx - w, cx, yu, c_lit)
            c.px(cx - w, yu, c_spec)
        # Lower point
        yl = bot_y - dy
        c.hline(cx - w, cx + w, yl, c_dark)
        c.hline(cx - w // 3, cx + w // 3, yl, c_mid)
        if lit_side > 0:
            c.hline(cx, cx + w, yl, c_lit)
            c.px(cx + w, yl, c_spec)
        else:
            c.hline(cx - w, cx, yl, c_lit)
            c.px(cx - w, yl, c_spec)

    # Hexagonal faceted crystal shaft
    f_inner = max(2, hw // 2)
    for y in range(s_top, s_bot + 1):
        c.hline(cx - hw, cx + hw, y, c_dark)
        c.hline(cx - f_inner, cx + f_inner, y, c_mid)
        if lit_side > 0:
            c.hline(cx + f_inner, cx + hw, y, c_lit)
            c.px(cx + f_inner, y, c_spec)
            c.px(cx + hw, y, (176, 134, 244, 255))
        else:
            c.hline(cx - hw, cx - f_inner, y, c_lit)
            c.px(cx - f_inner, y, c_spec)
            c.px(cx - hw, y, (176, 134, 244, 255))

    # Diagonal crystal sheen streaks
    for sy in (s_top + 18, (s_top + s_bot) // 2 + 16):
        c.line(cx - hw + 2, sy + 8, cx + hw - 2, sy - 6, c_spec, 1)

    # Glowing inner thunder diamond core
    mid_y = (s_top + s_bot) // 2
    c.blob([(cx, mid_y - 11), (cx + 5, mid_y), (cx, mid_y + 11), (cx - 5, mid_y)], (176, 118, 252, 255))
    c.blob([(cx, mid_y - 6), (cx + 3, mid_y), (cx, mid_y + 6), (cx - 3, mid_y)], cyan_core)
    c.vline(cx, mid_y - 3, mid_y + 3, (255, 252, 232, 255))

    # Clamped golden bronze containment rings (金箍)
    for gy in (s_top + 6, s_bot - 8):
        c.rect(cx - hw - 2, gy, (hw + 2) * 2 + 1, 5, gold_dark)
        c.hline(cx - hw - 2, cx + hw + 2, gy + 1, gold_mid)
        c.hline(cx - hw - 1, cx + hw + 1, gy, gold_hi)
        c.px(cx, gy + 2, cyan_core)


def _golden_chain(c: Canvas, x0: int, y0: int, x1: int, y1: int, sag: float, wrap: bool = False):
    """Suspended golden catenary chain; wrap=True spans seamlessly across x=479 -> x=0."""
    sh_col = (122, 80, 32, 255)
    mid_col = (218, 166, 66, 255)
    hi_col = (254, 230, 142, 255)
    end_x = x1 + W if wrap else x1
    span = max(1, end_x - x0)
    for step in range(span + 1):
        t = step / span
        xf = x0 + step
        px = xf % W
        yf = y0 + (y1 - y0) * t + 4.0 * sag * t * (1.0 - t)
        py = int(round(yf))
        # Alternating open/thick chain link silhouette every 4 pixels
        phase = step % 4
        if phase in (0, 1):
            c.px(px, py - 1, hi_col)
            c.px(px, py, mid_col)
            c.px(px, py + 1, sh_col)
        else:
            c.px(px, py, hi_col if phase == 2 else mid_col)
            c.px(px, py + 1, sh_col)


def draw_background_layers(style: str) -> tuple[Canvas, Canvas, Canvas]:
    """按最终遮挡顺序返回天空/中景/近景；合成后与旧单张背景逐像素一致。"""
    sky, mid, near = Canvas(W, H), Canvas(W, H), Canvas(W, H)
    top, bottom = SKY[style]
    _gradient(sky, top, bottom)

    if style in {"beijulu", "difu", "dongtian", "cave", "water"}:
        _stars(sky, (178, 207, 201, 255) if style != "difu" else (105, 157, 111, 255))

    if style == "dongsheng":
        sky.ellipse(375, 64, 27, 27, (240, 189, 126, 255))
        for x, y in ((35, 67), (185, 92), (330, 118)):
            _cloud(mid, x, y, (207, 156, 151, 255))
        _mountains(mid, 179, (99, 78, 102, 255), 2, 65)
        _mountains(mid, 210, (66, 65, 79, 255), 5, 55)
        for x in (60, 255, 400):
            near.rect(x, 201, 42, 28, (66, 55, 59, 255))
            near.blob([(x - 6, 202), (x + 21, 188), (x + 48, 202)], (100, 66, 65, 255))
    elif style == "xiniuhe":
        sky.ellipse(88, 66, 32, 32, (241, 170, 90, 255))
        _mountains(mid, 188, (139, 71, 62, 255), 3, 56)
        for x, w, h in ((22, 70, 60), (174, 86, 87), (342, 96, 66)):
            near.rect(x, 220 - h, w, h, (105, 58, 54, 255))
            near.rect(x - 5, 220 - h, w + 10, 7, (155, 81, 58, 255))
    elif style == "nanzhanbu":
        _cloud(mid, 45, 54, (218, 220, 199, 255)); _cloud(mid, 310, 85, (218, 220, 199, 255))
        _mountains(mid, 188, (118, 133, 125, 255), 4, 48)
        for x in (55, 195, 350):
            near.rect(x + 12, 159, 14, 67, (92, 77, 67, 255))
            for y, w in ((157, 50), (174, 40), (190, 30)):
                near.blob([(x, y), (x + 25, y - 10), (x + w, y), (x + w - 5, y + 4), (x + 4, y + 4)], (130, 79, 59, 255))
    elif style == "beijulu":
        for i in range(5):
            sky.line(0, 35 + i * 10, W, 12 + i * 11, (66, 130 + i * 8, 145 + i * 6, 255), 3)
        _mountains(mid, 183, (100, 135, 160, 255), 2, 90)
        _mountains(mid, 215, (60, 87, 119, 255), 6, 63)
        for i in range(13):
            x = i * 40 + 20
            peak = 183 - ((i * 17 + 26) % 90)
            near.line(x, peak, x + 10, peak + 22, (201, 225, 229, 255), 2)
    elif style == "tianjie":
        sky.ellipse(378, 56, 30, 30, (250, 231, 174, 255))
        for x, y in ((0, 75), (130, 117), (300, 145), (40, 200), (330, 218)):
            _cloud(mid, x, y, (229, 231, 216, 255))
        near.rect(190, 137, 106, 10, (174, 147, 108, 255))
        for x in (202, 228, 254, 280):
            near.rect(x, 101, 8, 38, (211, 191, 147, 255))
        near.blob([(181, 102), (243, 75), (306, 102)], (187, 125, 86, 255))
    elif style == "difu":
        _mountains(mid, 174, (43, 42, 57, 255), 2, 90)
        _mountains(mid, 217, (30, 33, 43, 255), 8, 50)
        near.rect(208, 121, 64, 103, (29, 31, 38, 255))
        near.blob([(188, 125), (240, 89), (292, 125)], (47, 48, 52, 255))
        for x, y in ((83, 128), (345, 103), (391, 178), (117, 203)):
            near.ellipse(x, y, 4, 7, (112, 172, 111, 255))
            near.px(x, y - 2, (211, 221, 153, 255))
    elif style == "yunhai":
        for x, y in ((-20, 55), (170, 88), (330, 45), (40, 160), (260, 178), (360, 225)):
            _cloud(mid, x, y, (200, 223, 226, 255))
        for x, y in ((90, 145), (350, 125)):
            near.ellipse(x, y, 40, 8, (124, 160, 175, 255))
            near.blob([(x - 32, y), (x + 32, y), (x + 8, y + 32), (x - 8, y + 25)], (83, 112, 132, 255))
    elif style == "dongtian":
        for x, y in ((15, 50), (300, 80), (160, 135)):
            _cloud(mid, x, y, (157, 198, 185, 255))
        near.ellipse(240, 160, 132, 24, (82, 126, 103, 255))
        near.blob([(115, 159), (365, 159), (285, 229), (218, 246), (170, 211)], (57, 91, 79, 255))
        near.ellipse(240, 121, 55, 20, (116, 178, 154, 255))
        near.ellipse(240, 121, 43, 14, (75, 127, 116, 255))
    elif style == "cave":
        _mountains(mid, 204, (38, 41, 52, 255), 4, 70)
        for i in range(16):
            x = i * 32
            depth = 18 + (i * 19) % 50
            near.blob([(x, 0), (x + 28, 0), (x + 15, depth)], (28, 31, 43, 255))
        for x in (75, 260, 410):
            near.line(x, 170, x + 5, 215, (88, 115, 124, 255), 2)
    elif style == "water":
        for x in (40, 170, 340, 440):
            mid.line(x, 0, x + 35, 190, (65, 135, 151, 255), 8)
        for i in range(25):
            x = (i * 61 + 30) % W; y = (i * 43 + 20) % 220
            mid.ellipse(x, y, 2 + i % 2, 2 + i % 2, (107, 185, 190, 255))
        _mountains(near, 222, (25, 72, 84, 255), 3, 35)
        for x in (45, 205, 385):
            near.line(x, 225, x - 8, 182, (111, 80, 116, 255), 5)
            near.line(x - 4, 204, x + 9, 190, (151, 105, 126, 255), 3)
    elif style == "fire":
        _mountains(mid, 195, (86, 43, 43, 255), 4, 72)
        for x in (45, 165, 300, 420):
            near.blob([(x, 224), (x + 5, 160), (x + 13, 194), (x + 20, 135), (x + 26, 224)], (164, 65, 39, 255))
            near.line(x + 12, 213, x + 19, 158, (231, 133, 57, 255), 3)
    elif style == "palace":
        for x, y in ((0, 78), (310, 64), (90, 181), (340, 206)):
            _cloud(mid, x, y, (220, 216, 196, 255))
        near.rect(55, 97, 370, 16, (146, 119, 100, 255))
        for x in (80, 150, 220, 290, 360):
            near.rect(x, 111, 18, 119, (179, 156, 126, 255))
            near.rect(x - 4, 111, 26, 7, (221, 194, 139, 255))
        near.blob([(35, 98), (240, 52), (445, 98)], (138, 88, 76, 255))
    elif style == "blood_sea":
        import math
        # Sky: faint crimson stars, misty blood-haze bands, pale blood moon with stepped glow
        for i in range(28):
            sky.px((i * 89 + 23) % W, (i * 29 + 11) % 92, (150, 78, 88, 255))
        _dither_band(sky, 118, 148, (72, 16, 28, 255), period=160, amp=5, phase=10)
        _dither_band(sky, 158, 196, (112, 26, 36, 255), period=120, amp=4, phase=55)
        mx, my = 360, 66
        _dither_ellipse(sky, mx, my, 58, 58, (74, 18, 30, 255), parity=0)
        sky.ellipse(mx, my, 46, 46, (94, 24, 34, 255))
        _dither_ellipse(sky, mx, my, 38, 38, (152, 54, 62, 255), parity=1)
        sky.ellipse(mx, my, 27, 27, (232, 174, 168, 255))
        sky.ellipse(mx - 4, my - 4, 19, 18, (246, 206, 198, 255))
        for cx, cy, r in ((mx + 8, my + 5, 6), (mx - 7, my + 9, 4), (mx + 5, my - 10, 3)):
            sky.ellipse(cx, cy, r, r - 1, (198, 128, 126, 255))
        # Soft wispy crimson cloud streaks drifting across the moon
        sky.ellipse(mx - 14, my + 12, 30, 2, (116, 36, 46, 255))
        _dither_ellipse(sky, mx - 10, my + 13, 36, 3, (96, 28, 38, 255), parity=0)
        sky.ellipse(mx + 18, my + 20, 24, 2, (88, 24, 34, 255))
        _dither_ellipse(sky, mx - 20, my - 15, 22, 2, (98, 28, 38, 255), parity=1)

        # Mid: distant jagged bone mountain ridges (asymmetric & seamless across 0..480)
        far_peaks = [
            (0, 166), (26, 134), (48, 158), (82, 98), (112, 148),
            (136, 128), (166, 162), (206, 90), (234, 144), (260, 122),
            (290, 158), (326, 108), (358, 150), (394, 118), (420, 160),
            (450, 104), (480, 166),
        ]
        _ridge(mid, far_peaks, (62, 32, 42, 255), rim=(128, 78, 84, 255), rim_dir=-1, rim_w=2)
        _dither_band(mid, 160, 178, (108, 28, 38, 255), period=160, amp=4, phase=30)
        near_peaks = [
            (0, 188), (22, 156), (48, 182), (72, 134), (108, 178),
            (134, 154), (162, 186), (194, 140), (220, 176), (258, 132),
            (288, 174), (316, 152), (344, 184), (382, 136), (412, 176),
            (436, 158), (460, 184), (480, 188),
        ]
        _ridge(mid, near_peaks, (42, 20, 28, 255), rim=(154, 102, 100, 255), rim_dir=1, rim_w=2)
        # Giant rib-bone silhouettes poking through distant ridge
        for rx, ry, dir_x in ((118, 162, -1), (326, 158, 1)):
            for k in range(3):
                bx = rx + k * 9 * dir_x
                mid.line(bx, ry + 18, bx + 5 * dir_x, ry - 4 + k * 4, (176, 136, 128, 255), 2)
                mid.line(bx + 5 * dir_x, ry - 4 + k * 4, bx + 12 * dir_x, ry - 12 + k * 5, (206, 166, 154, 255), 1)

        # Near: dark blood sea horizon + jagged obsidian reef spires + drifting blood mist
        near.rect(0, 222, W, H - 222, (34, 8, 14, 255))
        near.rect(0, 240, W, H - 240, (22, 6, 10, 255))
        for i in range(18):
            rx = (i * 53 + 11) % W
            ry = 226 + (i * 11) % 34
            rw = 14 + (i * 7) % 24
            near.hline(rx, rx + rw, ry, (124, 30, 42, 255) if i % 2 else (172, 62, 68, 255))
        # Reef spires (seamless spacing, sharp obsidian + crimson/bone rim)
        spires = [
            (32, 228, 152, 18, 1, -4),
            (88, 232, 122, 20, 1, 5),
            (116, 230, 168, 14, 1, -3),
            (178, 226, 178, 16, -1, 2),
            (248, 234, 114, 22, 1, -6),
            (278, 228, 162, 13, 1, 4),
            (334, 228, 144, 16, 1, -2),
            (402, 234, 128, 20, -1, 4),
            (448, 228, 166, 14, -1, -3),
        ]
        for cx, by, ty, hw, rside, lean in spires:
            _spire(near, cx, by, ty, hw, (22, 10, 16, 255), (146, 48, 56, 255), rside, lean)
            _spire(near, cx - lean // 2, by, min(by - 8, ty + 22), max(4, hw - 7), (14, 6, 10, 255), None, rside, lean)
        # Weathered bone horns beside hero spires
        near.line(96, 224, 112, 198, (186, 146, 136, 255), 3)
        near.line(112, 198, 120, 186, (218, 182, 168, 255), 2)
        near.line(238, 226, 220, 196, (176, 132, 126, 255), 3)
        near.line(220, 196, 212, 182, (212, 174, 162, 255), 2)
        # Drifting crimson blood mist band (seamless 480 period)
        _dither_band(near, 208, 222, (118, 28, 40, 255), period=160, amp=4, phase=20)
        _dither_band(near, 214, 224, (164, 48, 56, 255), period=240, amp=3, phase=95)
    elif style == "xiuluo":
        # Sky: vaulted crimson-gold chamber glow + faint rays + grand eclipse blood ring
        ex, ey = 240, 82
        _dither_ellipse(sky, ex, ey + 14, 180, 110, (48, 14, 18, 255), parity=0)
        sky.ellipse(ex, ey + 10, 132, 86, (68, 20, 20, 255))
        _dither_ellipse(sky, ex, ey, 96, 78, (108, 34, 24, 255), parity=1)
        # Subtle warm rays fanning behind the eclipse (clipped soft via dithering)
        for ang_deg in (-150, -125, -55, -30, 28, 152):
            import math
            rad = math.radians(ang_deg)
            for dist in range(54, 138):
                if dist % 2 == 0 or dist < 82:
                    rx = int(round(ex + math.cos(rad) * dist))
                    ry = int(round(ey + math.sin(rad) * dist))
                    sky.px(rx, ry, (108, 36, 26, 255))
                    sky.px(rx, ry + 1, (92, 30, 22, 255))
        # Grand eclipse blood ring
        _dither_ellipse(sky, ex, ey, 68, 68, (148, 52, 30, 255), parity=0)
        _ring(sky, ex, ey, 53, 44, (206, 74, 38, 255))
        _ring(sky, ex, ey, 46, 40, (242, 168, 68, 255))
        _ring(sky, ex, ey, 42, 38, (252, 224, 148, 255))
        sky.ellipse(ex, ey, 38, 38, (18, 7, 12, 255))
        sky.hline(ex - 10, ex + 10, ey - 39, (255, 240, 190, 255))
        sky.hline(ex - 8, ex + 8, ey + 39, (232, 102, 54, 255))
        # Vaulted dark corner shadows framing the grand hall sky
        for side in (-1, 1):
            pts = [(0 if side < 0 else W - 1, 0),
                   (115 if side < 0 else W - 115, 0),
                   (0 if side < 0 else W - 1, 78)]
            sky.blob(pts, (18, 6, 11, 255))
        # Floating golden/crimson embers (keep outside dark eclipse disc)
        for i in range(28):
            ax = (i * 71 + 17) % W
            ay = (i * 43 + 15) % 192
            if (ax - ex) ** 2 + (ay - ey) ** 2 < 42 ** 2:
                continue
            sky.px(ax, ay, (244, 184, 88, 255) if i % 3 == 0 else (196, 74, 48, 255))

        # Mid: distant floor band + silhouetted broken stone arches + war banners
        mid.rect(0, 206, W, H - 206, (30, 9, 14, 255))
        mid.hline(0, W - 1, 207, (116, 44, 32, 255))
        # Central bay stays open below the eclipse; flanked by tall curved stone arches
        arch_specs = [
            (72, 206, 48, 126, 26, 162, True),
            (184, 206, 36, 134, 20, 164, False),
            (296, 206, 36, 134, 20, 164, False),
            (408, 206, 48, 126, 26, 162, True),
        ]
        for cx, by, hw, ty, ihw, sy, broken in arch_specs:
            _stone_arch(mid, cx, by, hw, ty, ihw, sy, (38, 12, 18, 255), (156, 66, 40, 255), broken)
        # Silhouetted war banners flanking the arches
        banners = [
            (16, 98, 62, 1),
            (114, 108, 56, -1),
            (132, 92, 68, 1),
            (348, 92, 68, -1),
            (366, 108, 56, 1),
            (464, 98, 62, -1),
        ]
        for bx, ty, blen, sway in banners:
            _war_banner(mid, bx, ty, blen, (22, 8, 12, 255), (92, 18, 26, 255),
                        (134, 28, 34, 255), (206, 150, 66, 255), sway)

        # Near: grand fluted crimson-obsidian palace pillars + braziers + ceiling frieze
        near.rect(0, 226, W, H - 226, (20, 7, 11, 255))
        near.hline(0, W - 1, 226, (132, 62, 38, 255))
        near.rect(0, 0, W, 14, (18, 6, 10, 255))
        near.hline(0, W - 1, 14, (112, 46, 30, 255))
        for cx in (46, 162, 318, 434):
            pw = 28
            x0 = cx - pw // 2
            # Pedestal base
            near.rect(x0 - 6, 214, pw + 12, 18, (26, 9, 14, 255))
            near.rect(x0 - 4, 210, pw + 8, 6, (44, 14, 18, 255))
            near.hline(x0 - 4, x0 + pw + 3, 210, (164, 92, 46, 255))
            # Shaft
            near.rect(x0, 24, pw, 186, (28, 9, 14, 255))
            # Vertical flutes illuminated in crimson
            for fx in (x0 + 4, x0 + 10, x0 + 16, x0 + 22):
                near.rect(fx, 32, 3, 174, (64, 18, 24, 255))
                near.vline(fx + 1, 34, 204, (98, 28, 30, 255))
            # Inner gold-bronze edge highlight facing the central eclipse
            edge_x = x0 + pw - 2 if cx < 240 else x0 + 1
            near.vline(edge_x, 26, 208, (184, 116, 54, 255))
            # Crimson diamond rune sigil
            ry = 144
            near.blob([(cx, ry - 9), (cx + 5, ry), (cx, ry + 9), (cx - 5, ry)], (178, 46, 38, 255))
            near.blob([(cx, ry - 4), (cx + 2, ry), (cx, ry + 4), (cx - 2, ry)], (244, 166, 74, 255))
            # Capital & lintel bracket
            near.rect(x0 - 6, 16, pw + 12, 10, (42, 14, 18, 255))
            near.hline(x0 - 6, x0 + pw + 5, 25, (196, 132, 62, 255))
            near.hline(x0 - 8, x0 + pw + 7, 16, (148, 74, 42, 255))
        # Wall braziers flanking the inner eclipse bay
        for bx, side in ((180, 1), (300, -1)):
            near.hline(bx - 6 * side, bx, 128, (36, 14, 16, 255))
            near.rect(bx - 5, 122, 11, 7, (54, 22, 20, 255))
            near.hline(bx - 4, bx + 4, 122, (196, 124, 54, 255))
            near.blob([(bx - 4, 121), (bx, 107), (bx + 4, 121)], (228, 98, 40, 255))
            near.blob([(bx - 2, 121), (bx, 112), (bx + 2, 121)], (252, 212, 106, 255))
    elif style == "doushuai":
        import math
        # Sky: deep bronze-violet celestial forge with sweeping golden nebula glow
        nebula = [
            (72, 46, 72, 28, (64, 34, 74, 255)),
            (158, 72, 92, 34, (92, 44, 58, 255)),
            (244, 88, 118, 44, (132, 68, 44, 255)),
            (342, 114, 96, 34, (108, 52, 52, 255)),
            (418, 132, 74, 28, (76, 38, 66, 255)),
        ]
        for nx, ny, rx, ry, col in nebula:
            _dither_ellipse(sky, nx, ny, rx, ry, col, parity=0)
        for nx, ny, rx, ry, col in (
            (168, 74, 58, 20, (164, 94, 48, 255)),
            (244, 88, 72, 24, (196, 124, 54, 255)),
            (332, 110, 52, 18, (168, 96, 48, 255)),
            (244, 86, 36, 12, (232, 178, 86, 255)),
        ):
            _dither_ellipse(sky, nx, ny, rx, ry, col, parity=1)
        # Warm furnace horizon glow behind the alchemy cauldron
        _dither_ellipse(sky, 240, 210, 148, 72, (138, 64, 36, 255), parity=0)
        _dither_ellipse(sky, 240, 214, 98, 48, (186, 98, 42, 255), parity=1)
        # Starlight specks + tiny celestial cross-stars
        for i in range(40):
            sx = (i * 83 + 17) % W
            sy = (i * 37 + 9) % 142
            col = (248, 224, 152, 255) if i % 4 == 0 else (208, 184, 168, 255)
            sky.px(sx, sy, col)
            if i % 9 == 0:
                sky.px(sx - 1, sy, (214, 178, 112, 255))
                sky.px(sx + 1, sy, (214, 178, 112, 255))
                sky.px(sx, sy - 1, (214, 178, 112, 255))
                sky.px(sx, sy + 1, (214, 178, 112, 255))

        # Mid: curling ember clouds + giant Bagua alchemy furnace (八卦炼丹炉)
        mid.rect(0, 208, W, H - 208, (36, 20, 28, 255))
        mid.hline(0, W - 1, 209, (152, 92, 46, 255))
        # Curling clouds flanking the furnace
        for cx, cy, fl in ((48, 118, 1), (112, 166, 1), (428, 118, -1), (366, 166, -1), (20, 192, 1), (460, 192, -1)):
            _swirl_cloud(mid, cx, cy, (56, 30, 46, 255), (206, 128, 56, 255), fl)
        # Rising golden spirit smoke from chimney
        fx = 240
        for sy, sr, ox, col in (
            (59, 8, 0, (192, 128, 62, 255)),
            (47, 9, -4, (214, 152, 76, 255)),
            (36, 9, 4, (186, 122, 62, 255)),
            (25, 7, -2, (148, 92, 54, 255)),
        ):
            _dither_ellipse(mid, fx + ox, sy, sr, sr * 0.7, col, parity=sy % 2)
        # Octagonal Bagua golden halo ring + 8 trigram glyphs (all clear inside central bay & above terrace)
        halo_y = 136
        _ring(mid, fx, halo_y, 52, 49, (194, 136, 60, 255))
        _ring(mid, fx, halo_y, 46, 44, (146, 90, 42, 255))
        for k in range(8):
            ang = k * math.pi / 4.0
            tx = int(round(fx + math.cos(ang) * 58))
            ty = int(round(halo_y + math.sin(ang) * 58))
            for bar in range(3):
                by = ty - 3 + bar * 3
                broken = ((k + bar) % 2 == 1)
                if broken:
                    mid.hline(tx - 4, tx - 1, by, (238, 184, 88, 255))
                    mid.hline(tx + 1, tx + 4, by, (238, 184, 88, 255))
                else:
                    mid.hline(tx - 4, tx + 4, by, (238, 184, 88, 255))
        # Tripod legs
        bronze_dark = (46, 24, 24, 255)
        bronze_mid = (84, 46, 34, 255)
        bronze_hi = (196, 132, 58, 255)
        gold_hot = (248, 206, 104, 255)
        for dx in (-22, 0, 22):
            mid.blob([(fx + dx - 6, 166), (fx + dx + 6, 166), (fx + dx + 4 + (dx // 7), 209), (fx + dx - 4 + (dx // 7), 209)], bronze_dark)
            mid.vline(fx + dx - 3, 170, 206, bronze_hi)
        # Ornate dragon-ear side handles (nestled inside Bagua halo)
        for side in (-1, 1):
            hx = fx + side * 40
            _ring(mid, hx, 128, 9, 5, bronze_hi)
            mid.ellipse(hx + side * 4, 120, 4, 3, bronze_mid)
            mid.px(hx + side * 5, 119, gold_hot)
        # Cauldron belly & decorative gold bands
        mid.ellipse(fx, 146, 38, 26, bronze_dark)
        mid.ellipse(fx - 3, 142, 31, 20, bronze_mid)
        mid.hline(fx - 36, fx + 36, 134, bronze_hi)
        mid.hline(fx - 37, fx + 37, 158, bronze_hi)
        # Glowing furnace mouth behind bronze grate bars
        mid.ellipse(fx, 148, 15, 12, (218, 96, 38, 255))
        mid.ellipse(fx, 150, 10, 8, gold_hot)
        for gx in (fx - 8, fx - 3, fx + 2, fx + 7):
            mid.vline(gx, 137, 160, bronze_dark)
        # Stepped domed lid & pagoda chimney crown
        mid.ellipse(fx, 121, 31, 10, bronze_dark)
        mid.hline(fx - 31, fx + 31, 121, bronze_hi)
        mid.rect(fx - 15, 92, 30, 25, bronze_dark)
        mid.rect(fx - 11, 96, 22, 17, bronze_mid)
        mid.rect(fx - 5, 99, 10, 10, (238, 148, 54, 255))
        mid.rect(fx - 2, 101, 4, 6, gold_hot)
        mid.blob([(fx - 22, 94), (fx, 76), (fx + 22, 94)], bronze_dark)
        mid.line(fx - 22, 94, fx, 76, bronze_hi, 1)
        mid.line(fx + 22, 94, fx, 76, bronze_hi, 1)
        mid.rect(fx - 7, 68, 14, 10, bronze_dark)
        mid.hline(fx - 9, fx + 9, 68, bronze_hi)
        # Floating amber sparks
        for sx, sy in ((186, 104), (294, 92), (198, 164), (282, 158), (218, 76), (264, 72), (156, 138), (322, 136)):
            mid.px(sx, sy, gold_hot)
            mid.px(sx, sy + 1, (226, 120, 44, 255))

        # Near: glowing bronze lattice pillars (open fretwork) + upper frieze + hanging lanterns
        near.rect(0, 228, W, H - 228, (28, 16, 22, 255))
        near.hline(0, W - 1, 228, (186, 118, 48, 255))
        near.rect(0, 0, W, 12, (32, 18, 22, 255))
        near.hline(0, W - 1, 12, (196, 128, 52, 255))
        for cx in (46, 162, 318, 434):
            pw = 26
            x0 = cx - pw // 2
            # Pedestal base
            near.rect(x0 - 5, 214, pw + 10, 16, (34, 18, 22, 255))
            near.hline(x0 - 5, x0 + pw + 4, 214, (206, 140, 60, 255))
            # Outer vertical bronze stiles (open interior for lattice transparency)
            near.rect(x0, 22, 4, 192, (36, 20, 22, 255))
            near.rect(x0 + pw - 4, 22, 4, 192, (36, 20, 22, 255))
            near.vline(x0 + 4, 24, 212, (208, 132, 54, 255))
            near.vline(x0 + pw - 5, 24, 212, (208, 132, 54, 255))
            # Glowing geometric lattice crossbars
            for ly in range(30, 210, 18):
                near.rect(x0 + 4, ly, pw - 8, 3, (36, 20, 22, 255))
                near.hline(x0 + 4, x0 + pw - 5, ly, (226, 158, 66, 255))
                # Diamond/center bar inside each bay
                mid_y = ly + 9
                near.rect(cx - 2, ly + 3, 4, 15, (36, 20, 22, 255))
                near.px(cx - 4, mid_y, (242, 188, 86, 255))
                near.px(cx + 3, mid_y, (242, 188, 86, 255))
                near.hline(cx - 1, cx, mid_y, (248, 212, 114, 255))
            # Capital bracket
            near.rect(x0 - 6, 12, pw + 12, 10, (44, 24, 24, 255))
            near.hline(x0 - 6, x0 + pw + 5, 21, (232, 172, 76, 255))
        # Hanging bronze-gold lanterns flanking the center furnace bay
        for lx, anchor_x in ((180, 168), (300, 312)):
            near.hline(min(lx, anchor_x), max(lx, anchor_x), 34, (44, 24, 24, 255))
            near.vline(lx, 34, 42, (196, 132, 56, 255))
            near.rect(lx - 5, 42, 11, 3, (44, 24, 24, 255))
            near.rect(lx - 4, 45, 9, 13, (238, 156, 56, 255))
            near.rect(lx - 2, 47, 5, 9, (254, 224, 132, 255))
            near.rect(lx - 5, 58, 11, 3, (44, 24, 24, 255))
            near.vline(lx, 61, 67, (206, 132, 52, 255))
    elif style == "penglai":
        import math
        # Sky: azure-rose immortal dawn sky with golden morning sun & drifting clouds
        _dither_band(sky, 76, 128, (72, 138, 166, 255), period=240, amp=4, phase=18)
        _dither_band(sky, 118, 164, (158, 152, 156, 255), period=160, amp=3, phase=64)
        _dither_band(sky, 156, 206, (238, 172, 136, 255), period=240, amp=4, phase=110)
        # Fading dawn stars in high azure vault
        for i in range(20):
            sx = (i * 97 + 31) % W
            sy = (i * 23 + 9) % 64
            sky.px(sx, sy, (214, 236, 242, 255) if i % 3 == 0 else (156, 198, 222, 255))
            if i in (3, 11, 17):
                for dx, dy in ((-1, 0), (1, 0), (0, -1), (0, 1)):
                    sky.px(sx + dx, sy + dy, (176, 214, 230, 255))
        # Golden morning sun & concentric rose-amber glow
        sun_x, sun_y = 358, 72
        _dither_ellipse(sky, sun_x, sun_y + 6, 86, 62, (226, 146, 124, 255), parity=0)
        _dither_ellipse(sky, sun_x, sun_y + 2, 62, 52, (242, 178, 122, 255), parity=1)
        sky.ellipse(sun_x, sun_y, 42, 42, (246, 196, 128, 255))
        _dither_ellipse(sky, sun_x, sun_y, 34, 34, (252, 220, 146, 255), parity=0)
        sky.ellipse(sun_x, sun_y, 25, 25, (255, 238, 172, 255))
        sky.ellipse(sun_x - 3, sun_y - 3, 17, 16, (255, 250, 212, 255))
        # Warm horizon sun-glow behind floating islands
        _dither_ellipse(sky, sun_x, 196, 136, 42, (248, 198, 138, 255), parity=1)
        # Drifting dawn cloud wisps across upper sky & sun face
        for cx, cy, fl in ((74, 54, 1), (204, 44, -1), (430, 58, -1)):
            _swirl_cloud(sky, cx, cy, (238, 198, 182, 255), (252, 228, 176, 255), fl)
        sky.ellipse(sun_x - 18, sun_y + 11, 34, 3, (236, 168, 142, 255))
        sky.hline(sun_x - 36, sun_x + 14, sun_y + 9, (252, 224, 164, 255))
        sky.ellipse(sun_x + 16, sun_y + 18, 26, 2, (228, 156, 138, 255))

        # Mid: emerald floating immortal islands with pavilion silhouettes, auspicious clouds & white cranes
        # Distant sea-horizon mist bank (seamless 480 period)
        _dither_band(mid, 186, 212, (196, 206, 192, 255), period=240, amp=4, phase=40)
        # Three floating emerald immortal islands framed cleanly in the open central vista
        _floating_island(mid, 146, 126, 44, 54, 22, sun_side=1, waterfall=True)
        _immortal_pavilion(mid, 156, 125, tiers=2, scale=1)
        _floating_island(mid, 256, 102, 34, 46, 18, sun_side=1, waterfall=False)
        _immortal_pavilion(mid, 260, 101, tiers=2, scale=1)
        _floating_island(mid, 352, 138, 26, 36, 14, sun_side=-1, waterfall=False)
        _immortal_pavilion(mid, 352, 137, tiers=1, scale=1)
        # Auspicious clouds wreathing the floating island roots
        for cx, cy, fl in ((104, 152, 1), (186, 162, -1), (236, 140, 1), (298, 130, -1), (342, 166, 1)):
            _swirl_cloud(mid, cx, cy, (242, 214, 198, 255), (166, 214, 198, 255), fl)
        # Five white immortal cranes soaring toward the golden sun
        for cr_x, cr_y, fl, w_up in (
            (188, 78, 1, True),
            (206, 68, 1, False),
            (224, 72, 1, True),
            (308, 60, 1, True),
            (326, 52, 1, False),
        ):
            _crane(mid, cr_x, cr_y, flip=fl, wing_up=w_up)

        # Near: jade sea waves, shimmering turquoise mist, jade sea rocks & gnarled cliffside pines
        near.rect(0, 218, W, H - 218, (20, 68, 80, 255))
        near.rect(0, 238, W, H - 238, (14, 48, 62, 255))
        near.hline(0, W - 1, 218, (96, 192, 188, 255))
        # Turquoise wave crests & golden dawn sun-path reflections
        for i in range(26):
            wx = (i * 59 + 13) % (W - 26)
            wy = 221 + (i * 9) % 42
            ww = 12 + (i * 5) % 16
            if 324 <= wx <= 386 and i % 2 == 0:
                near.hline(wx, wx + ww, wy, (248, 214, 142, 255))
            else:
                near.hline(wx, wx + ww, wy, (82, 178, 180, 255) if i % 2 == 0 else (44, 122, 130, 255))
        # Shimmering turquoise mist over waves (seamless 480-divisible periods 160 & 240)
        _dither_band(near, 204, 220, (86, 194, 188, 255), period=160, amp=4, phase=25)
        _dither_band(near, 210, 222, (166, 236, 222, 255), period=240, amp=3, phase=105)
        # Sculpted jade sea rocks rising through the surf
        for rx, ty, hw, lside in (
            (38, 168, 26, 1),
            (182, 194, 18, 1),
            (314, 190, 20, 1),
            (442, 164, 26, -1),
        ):
            _jade_sea_rock(near, rx, 234, ty, hw, lit_side=lside)
        # Gnarled cliffside immortal pines framing left & right cliffs
        _gnarled_pine(near, 26, 180, dir_x=1)
        _gnarled_pine(near, 454, 176, dir_x=-1)
    elif style == "leichi":
        import math
        # Sky: deep violet-indigo storm-vault sky with crackling golden-cyan lightning arcs
        storm_glows = [
            (84, 48, 86, 32, (48, 24, 92, 255)),
            (240, 56, 132, 42, (68, 34, 124, 255)),
            (396, 52, 88, 32, (52, 26, 98, 255)),
            (152, 92, 78, 26, (88, 52, 154, 255)),
            (328, 90, 78, 26, (76, 62, 158, 255)),
        ]
        for gx, gy, rx, ry, col in storm_glows:
            _dither_ellipse(sky, gx, gy, rx, ry, col, parity=0)
        for gx, gy, rx, ry, col in (
            (142, 68, 48, 18, (112, 136, 214, 255)),
            (240, 62, 64, 22, (164, 122, 106, 255)),
            (342, 70, 48, 18, (118, 96, 198, 255)),
            (240, 220, 186, 58, (112, 56, 178, 255)),
            (240, 226, 118, 36, (88, 156, 212, 255)),
        ):
            _dither_ellipse(sky, gx, gy, rx, ry, col, parity=1)
        # Celestial static sparks in the dark storm vault
        for i in range(34):
            sx = (i * 79 + 19) % W
            sy = (i * 31 + 7) % 136
            sky.px(sx, sy, (250, 218, 126, 255) if i % 4 == 0 else (184, 168, 246, 255))
        # Crackling golden & electric-cyan lightning arcs across the storm vault
        _lightning_bolt(
            sky,
            [(128, 0), (138, 22), (124, 42), (144, 68), (134, 92), (150, 118), (142, 142)],
            core_col=(224, 252, 255, 255),
            mid_col=(96, 218, 255, 255),
            glow_col=(92, 118, 226, 255),
            branches=[
                (138, 22, 158, 38),
                (124, 42, 104, 60),
                (144, 68, 166, 86),
                (134, 92, 116, 112),
            ],
        )
        _lightning_bolt(
            sky,
            [(246, 0), (234, 20), (252, 42), (236, 66), (244, 88), (232, 108)],
            core_col=(255, 250, 214, 255),
            mid_col=(250, 208, 96, 255),
            glow_col=(168, 116, 186, 255),
            branches=[
                (234, 20, 212, 36),
                (252, 42, 274, 58),
                (236, 66, 216, 84),
            ],
        )
        _lightning_bolt(
            sky,
            [(364, 0), (352, 24), (368, 48), (348, 74), (360, 98), (344, 128)],
            core_col=(255, 248, 206, 255),
            mid_col=(128, 228, 255, 255),
            glow_col=(118, 92, 216, 255),
            branches=[
                (352, 24, 332, 42),
                (368, 48, 390, 66),
                (348, 74, 328, 92),
            ],
        )

        # Mid: swirling storm clouds + towering thunder-rune obelisks + central thunder seal
        mid.rect(0, 206, W, H - 206, (24, 12, 46, 255))
        mid.hline(0, W - 1, 206, (148, 108, 216, 255))
        _dither_band(mid, 168, 198, (48, 26, 92, 255), period=240, amp=5, phase=20)
        # Swirling storm clouds (upper & mid banks)
        for cx, cy, fl, rim_c in (
            (46, 44, 1, (132, 188, 246, 255)),
            (168, 34, -1, (226, 178, 88, 255)),
            (312, 36, 1, (226, 178, 88, 255)),
            (432, 44, -1, (132, 188, 246, 255)),
            (34, 178, 1, (152, 104, 232, 255)),
            (136, 188, -1, (118, 208, 248, 255)),
            (344, 188, 1, (118, 208, 248, 255)),
            (446, 178, -1, (152, 104, 232, 255)),
        ):
            _swirl_cloud(mid, cx, cy, (34, 18, 64, 255), rim_c, fl)
        # Central floating Nine-Heavens Thunder Seal halo (九天雷印)
        seal_x, seal_y = 240, 140
        _ring(mid, seal_x, seal_y, 36, 33, (214, 166, 74, 255))
        _ring(mid, seal_x, seal_y, 28, 26, (114, 218, 252, 255))
        mid.blob([(seal_x, seal_y - 14), (seal_x + 14, seal_y), (seal_x, seal_y + 14), (seal_x - 14, seal_y)], (76, 42, 138, 255))
        mid.blob([(seal_x, seal_y - 8), (seal_x + 8, seal_y), (seal_x, seal_y + 8), (seal_x - 8, seal_y)], (248, 212, 106, 255))
        mid.blob([(seal_x, seal_y - 4), (seal_x + 4, seal_y), (seal_x, seal_y + 4), (seal_x - 4, seal_y)], (196, 248, 255, 255))
        for k in range(8):
            ang = k * math.pi / 4.0
            rx = int(round(seal_x + math.cos(ang) * 42))
            ry = int(round(seal_y + math.sin(ang) * 42))
            mid.rect(rx - 1, ry - 1, 3, 3, (248, 212, 106, 255) if k % 2 == 0 else (126, 232, 255, 255))
        # Four towering thunder-rune obelisks
        for ox, top_y, bhw, thw, lside in (
            (94, 72, 14, 8, 1),
            (188, 56, 15, 9, 1),
            (292, 56, 15, 9, -1),
            (386, 72, 14, 8, -1),
        ):
            _thunder_obelisk(mid, ox, 206, top_y, bhw, thw, lit_side=lside)

        # Near: glowing thunder pool + floating violet crystal pillars + suspended golden chains
        # Upper storm vault cornice
        near.rect(0, 0, W, 10, (20, 10, 38, 255))
        near.hline(0, W - 1, 10, (206, 158, 68, 255))
        # Glowing thunder pool basin & plasma ripples (y = 222..270)
        near.rect(0, 222, W, H - 222, (46, 22, 92, 255))
        near.rect(0, 236, W, H - 236, (68, 34, 134, 255))
        near.rect(0, 252, W, H - 252, (36, 18, 74, 255))
        near.hline(0, W - 1, 222, (226, 178, 78, 255))
        near.hline(0, W - 1, 223, (124, 228, 255, 255))
        for i in range(28):
            px = (i * 53 + 9) % (W - 24)
            py = 227 + (i * 11) % 38
            pw = 10 + (i * 7) % 16
            col = (138, 234, 255, 255) if i % 3 == 0 else ((248, 210, 104, 255) if i % 4 == 1 else (164, 102, 242, 255))
            near.hline(px, px + pw, py, col)
        # Shimmering electric plasma mist above the thunder pool (seamless 480-divisible periods)
        _dither_band(near, 210, 222, (132, 74, 218, 255), period=160, amp=4, phase=15)
        _dither_band(near, 215, 224, (112, 216, 250, 255), period=240, amp=3, phase=90)
        # Suspended golden chains linking the floating crystal pillars (including seamless 434 -> 480/0 -> 46 wrap!)
        _golden_chain(near, 46, 62, 152, 54, sag=18.0, wrap=False)
        _golden_chain(near, 46, 146, 152, 152, sag=14.0, wrap=False)
        _golden_chain(near, 152, 54, 328, 54, sag=22.0, wrap=False)
        _golden_chain(near, 328, 54, 434, 62, sag=18.0, wrap=False)
        _golden_chain(near, 328, 152, 434, 146, sag=14.0, wrap=False)
        _golden_chain(near, 434, 62, 46, 62, sag=16.0, wrap=True)
        # Vertical anchor chains dropping from upper vault cornice to outer pillars
        for vx in (46, 152, 328, 434):
            for cy in range(11, 34):
                near.px(vx, cy, (248, 214, 114, 255) if cy % 2 == 0 else (156, 108, 44, 255))
                near.px(vx + 1, cy, (124, 82, 34, 255))
        # Four floating double-terminated violet crystal pillars
        for cx, ty, by, hw, lside in (
            (46, 30, 190, 11, 1),
            (152, 24, 196, 12, 1),
            (328, 24, 196, 12, -1),
            (434, 30, 190, 11, -1),
        ):
            _crystal_pillar(near, cx, ty, by, hw, lit_side=lside)
        # Rising electric sparks above the thunder pool
        for i in range(18):
            sx = (i * 67 + 24) % W
            sy = 186 + (i * 13) % 32
            near.px(sx, sy, (176, 246, 255, 255) if i % 2 == 0 else (252, 222, 122, 255))
    return sky, mid, near


def draw_background(style: str) -> Canvas:
    out = Canvas(W, H)
    for layer in draw_background_layers(style):
        out.stamp(layer, 0, 0)
    return out


def main():
    from PIL import Image

    os.makedirs(OUT_DIR, exist_ok=True)
    images = []
    meta = {}
    for style in STYLES:
        layers = draw_background_layers(style)
        composite = Canvas(W, H)
        for layer in layers:
            composite.stamp(layer, 0, 0)
        a = composite.a.copy()
        b = draw_background(style).a.copy()
        assert (a == b).all() and bool((a[..., 3] == 255).all()), style
        img = Image.fromarray(a, mode="RGBA")
        images.append(img)
        save_png(img, os.path.join(OUT_DIR, f"bg_{style}.png"))
        repeated = draw_background_layers(style)
        for suffix, layer, check in zip(("sky", "mid", "near"), layers, repeated):
            assert layer.a.tobytes() == check.a.tobytes()
            save_png(Image.fromarray(layer.a, mode="RGBA"), os.path.join(OUT_DIR, f"bg_{style}_{suffix}.png"))
        meta[style] = {"texture": f"bg_{style}.png", "sky_texture": f"bg_{style}_sky.png",
                       "mid_texture": f"bg_{style}_mid.png", "near_texture": f"bg_{style}_near.png",
                       "parallax": [0.0, 0.12, 0.28], "size": [W, H]}
    atlas = sheet(images, W, H, 2)
    os.makedirs(PREVIEW_DIR, exist_ok=True)
    save_png(atlas, os.path.join(PREVIEW_DIR, "background_preview.png"))
    wave3 = [images[STYLES.index(s)] for s in ("penglai", "leichi")]
    save_png(sheet(wave3, W, H, 1), os.path.join(PREVIEW_DIR, "bg_wave3_preview.png"))
    manifest = {"generator": "tools/pixelart/background_sprites.py", "styles": meta}
    with open(os.path.join(OUT_DIR, "manifest.json"), "w", encoding="utf-8") as f:
        json.dump(manifest, f, ensure_ascii=False, indent=2, sort_keys=True)
        f.write("\n")
    print(f"[pixelart] {len(STYLES)} 套 480×270 分层背景（合成图 + 3 层）→ {os.path.relpath(OUT_DIR, ROOT)}")


if __name__ == "__main__":
    main()
