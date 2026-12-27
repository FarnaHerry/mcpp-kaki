"""全 Boss 专属头像图标生成器：data/enemies.json 中 flags 含 "boss" 的全部 13 位 Boss（24×24）。

每只 Boss 独立绘制廓形、头饰/角/冠、五官与标志性元素，不做简单换色复用。
产出：assets/textures/boss_icons/boss_<id>.png、boss_icons_sheet.png、manifest.json；
docs/art/boss_icons_preview.png 为 ×6 预览。
确定性：同参数重跑 bit-identical；可用 validate.py --module boss_icon_sprites 校验。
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

FRAME = 24
COLS = 5
ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
OUT_DIR = os.path.join(ROOT, "assets", "textures", "boss_icons")
PREVIEW_DIR = os.path.join(ROOT, "docs", "art")

OUTLINE = (24, 20, 34, 255)
WHITE = (246, 248, 244, 255)
GOLD = (232, 190, 82, 255)
GOLD_D = (168, 122, 42, 255)
RED = (224, 62, 54, 255)
RED_HI = (255, 138, 110, 255)
INK = (44, 42, 58, 255)


def _eyes_pair(c: Canvas, lx: int, rx: int, y: int, color, hi=WHITE, w: int = 3, h: int = 2) -> None:
    c.rect(lx, y, w, h, color)
    c.rect(rx, y, w, h, color)
    if h >= 2:
        c.px(lx + 1, y, hi)
        c.px(rx + 1, y, hi)


def _chi_tong_mo_lang() -> Canvas:
    """赤瞳魔狼：暗绯狼首、尖耳、赤红血瞳、獠牙。"""
    c = Canvas(FRAME, FRAME)
    fur = (88, 38, 48, 255)
    fur_hi = (132, 58, 68, 255)
    fur_d = (56, 24, 34, 255)
    # 尖耳
    c.blob([(4, 11), (5, 2), (10, 8)], fur)
    c.blob([(19, 11), (18, 2), (13, 8)], fur)
    c.blob([(6, 9), (6, 4), (9, 8)], RED)
    c.blob([(17, 9), (17, 4), (14, 8)], RED)
    # 狼头与颊毛
    c.blob([(12, 6), (19, 10), (21, 15), (17, 19), (12, 21), (7, 19), (3, 15), (5, 10)], fur)
    c.blob([(12, 7), (17, 10), (16, 15), (8, 15), (7, 10)], fur_hi)
    # 额间裂纹魔印
    c.line(12, 7, 12, 10, RED, 1)
    c.px(11, 8, RED_HI)
    c.px(13, 8, RED_HI)
    # 赤瞳（凶斜）
    c.rect(6, 11, 4, 2, RED)
    c.rect(14, 11, 4, 2, RED)
    c.px(8, 12, RED_HI)
    c.px(15, 12, RED_HI)
    c.px(9, 11, WHITE)
    c.px(14, 11, WHITE)
    # 吻部与獠牙
    c.ellipse(12, 16.5, 4.2, 3.0, fur_d)
    c.rect(10, 15, 4, 2, OUTLINE)
    c.hline(8, 15, 18, INK)
    c.rect(8, 18, 2, 2, WHITE)
    c.rect(14, 18, 2, 2, WHITE)
    c.px(11, 18, WHITE)
    c.px(12, 18, WHITE)
    return c


def _jian_zhong_shou_ling() -> Canvas:
    """剑冢守灵：古铁面甲、幽青剑魂瞳、背后斜插残剑。"""
    c = Canvas(FRAME, FRAME)
    steel = (142, 156, 174, 255)
    steel_hi = (206, 222, 238, 255)
    steel_d = (86, 98, 118, 255)
    cyan = (98, 224, 238, 255)
    # 背后交叉双古剑
    c.line(3, 3, 19, 19, steel_d, 2)
    c.line(20, 3, 4, 19, steel_d, 2)
    c.line(3, 3, 8, 8, steel_hi, 1)
    c.line(20, 3, 15, 8, steel_hi, 1)
    c.line(2, 6, 6, 2, GOLD_D, 1)
    c.line(17, 2, 21, 6, GOLD_D, 1)
    # 头盔与面甲
    c.blob([(12, 4), (17, 7), (18, 15), (12, 21), (6, 15), (7, 7)], steel)
    c.rect(10, 4, 4, 4, GOLD)
    c.rect(7, 9, 10, 8, INK)
    c.hline(7, 16, 15, steel_d)
    c.hline(8, 15, 18, steel_hi)
    # 面甲竖缝与裂纹
    c.vline(12, 10, 17, steel_d)
    c.line(15, 6, 14, 10, OUTLINE, 1)
    # 幽青眼
    _eyes_pair(c, 8, 13, 11, cyan, WHITE, 3, 2)
    # 额间微光
    c.px(12, 6, WHITE)
    c.px(12, 7, cyan)
    return c


def _you_gu_chi_long() -> Canvas:
    """幽谷螭龙：碧青龙首、金鹿角、飘须、幽绿金瞳。"""
    c = Canvas(FRAME, FRAME)
    jade = (46, 146, 140, 255)
    jade_hi = (98, 198, 186, 255)
    jade_d = (28, 92, 92, 255)
    # 金龙角
    c.line(7, 8, 3, 3, GOLD, 2)
    c.line(5, 5, 7, 2, GOLD, 1)
    c.line(16, 8, 20, 3, GOLD, 2)
    c.line(18, 5, 16, 2, GOLD, 1)
    # 鬓须外展
    c.line(6, 13, 3, 17, jade_hi, 2)
    c.line(17, 13, 20, 17, jade_hi, 2)
    # 龙头
    c.blob([(12, 6), (18, 9), (19, 15), (15, 20), (9, 20), (5, 15), (6, 9)], jade)
    c.blob([(12, 7), (16, 10), (16, 15), (8, 15), (8, 10)], jade_hi)
    # 额鳞与鼻脊
    c.rect(10, 8, 4, 3, GOLD_D)
    c.px(11, 8, GOLD)
    c.px(12, 8, GOLD)
    # 龙瞳
    _eyes_pair(c, 7, 14, 11, (240, 224, 96, 255), WHITE, 3, 2)
    # 长吻与龙须
    c.rect(8, 15, 8, 4, jade_d)
    c.px(9, 16, INK)
    c.px(14, 16, INK)
    c.line(8, 17, 4, 21, GOLD, 1)
    c.line(15, 17, 19, 21, GOLD, 1)
    c.hline(9, 14, 18, WHITE)
    return c


def _di_xin_huo_lin() -> Canvas:
    """地心火麟：熔岩麒麟首、炽焰鬃毛、双炽角、金白眼。"""
    c = Canvas(FRAME, FRAME)
    lava = (206, 72, 30, 255)
    lava_hi = (255, 154, 48, 255)
    ember = (255, 224, 96, 255)
    char = (82, 34, 28, 255)
    # 火焰鬃毛环
    c.blob([(12, 2), (16, 5), (21, 7), (20, 14), (17, 20), (12, 21),
            (7, 20), (4, 14), (3, 7), (8, 5)], lava)
    c.blob([(12, 3), (15, 6), (19, 9), (16, 15), (8, 15), (5, 9), (9, 6)], lava_hi)
    # 熔岩麟首
    c.blob([(12, 7), (17, 10), (17, 16), (12, 20), (7, 16), (7, 10)], char)
    # 烈焰双角
    c.line(9, 9, 7, 3, ember, 2)
    c.line(15, 9, 17, 3, ember, 2)
    # 额火纹
    c.rect(11, 8, 2, 4, lava_hi)
    c.px(11, 9, ember)
    c.px(12, 9, ember)
    # 炽白眼
    _eyes_pair(c, 8, 13, 12, ember, WHITE, 3, 2)
    # 熔裂颌部
    c.hline(9, 14, 16, lava_hi)
    c.px(10, 17, ember)
    c.px(13, 17, ember)
    c.rect(9, 18, 6, 2, lava)
    return c


def _zhen_shou_jiang() -> Canvas:
    """镇守将：海蓝龙鳞兜鍪、赤缨、金额饰、冷峻面甲。"""
    c = Canvas(FRAME, FRAME)
    sea = (38, 118, 168, 255)
    sea_hi = (88, 176, 224, 255)
    face = (212, 188, 166, 255)
    # 红缨盔顶
    c.blob([(12, 2), (16, 4), (15, 6), (9, 6), (8, 4)], RED)
    c.px(11, 3, RED_HI)
    c.px(12, 3, RED_HI)
    # 兜鍪与护颊
    c.blob([(12, 5), (19, 9), (20, 17), (16, 21), (8, 21), (4, 17), (5, 9)], sea)
    c.blob([(12, 6), (17, 9), (16, 12), (8, 12), (7, 9)], sea_hi)
    # 金色海浪额饰
    c.hline(6, 17, 10, GOLD)
    c.rect(10, 7, 4, 4, GOLD)
    c.px(11, 8, WHITE)
    # 脸部与锐目
    c.rect(8, 12, 8, 6, face)
    c.hline(8, 15, 12, INK)
    _eyes_pair(c, 8, 13, 13, (124, 232, 255, 255), WHITE, 3, 2)
    # 颌甲
    c.rect(7, 17, 10, 4, sea)
    c.rect(10, 17, 4, 4, GOLD_D)
    c.hline(8, 15, 19, sea_hi)
    return c


def _shou_ta_jin_gang() -> Canvas:
    """守塔金刚：鎏金佛环、明王怒冠、金面怒目、额间朱砂。"""
    c = Canvas(FRAME, FRAME)
    bronze = (218, 170, 56, 255)
    bronze_hi = (250, 224, 128, 255)
    bronze_d = (146, 98, 28, 255)
    # 佛光背环
    c.ellipse(12, 12, 9.5, 9.5, GOLD_D)
    c.ellipse(12, 12, 8.2, 8.2, (88, 62, 24, 255))
    # 五叶佛冠
    c.blob([(12, 2), (16, 6), (18, 9), (6, 9), (8, 6)], bronze)
    c.rect(11, 3, 2, 5, bronze_hi)
    c.px(8, 6, RED)
    c.px(15, 6, RED)
    # 宽阔金面
    c.ellipse(12, 13.5, 6.2, 6.6, bronze)
    c.ellipse(12, 12.2, 4.8, 4.0, bronze_hi)
    # 额间朱砂
    c.rect(11, 10, 2, 2, RED)
    # 怒目与浓眉
    c.line(7, 11, 10, 12, INK, 1)
    c.line(16, 11, 13, 12, INK, 1)
    _eyes_pair(c, 8, 13, 13, WHITE, (255, 112, 62, 255), 3, 2)
    # 金刚怒口与耳垂
    c.rect(9, 17, 6, 2, bronze_d)
    c.hline(10, 13, 17, WHITE)
    c.rect(4, 14, 2, 5, bronze_hi)
    c.rect(18, 14, 2, 5, bronze_hi)
    return c


def _xin_yuan_shi_xiang() -> Canvas:
    """心猿石像：斑驳石猴面、青苔裂纹、金箍额环、幽金双瞳。"""
    c = Canvas(FRAME, FRAME)
    stone = (162, 154, 136, 255)
    stone_hi = (206, 198, 176, 255)
    stone_d = (102, 96, 86, 255)
    moss = (86, 132, 78, 255)
    # 猴耳
    c.ellipse(4.5, 12.5, 2.5, 3.0, stone_d)
    c.ellipse(19.5, 12.5, 2.5, 3.0, stone_d)
    # 石猴头颅
    c.ellipse(12, 12.5, 7.2, 7.6, stone)
    c.ellipse(12, 11.0, 5.2, 4.6, stone_hi)
    # 桃心猴面
    c.blob([(7, 12), (10, 10), (12, 11), (14, 10), (17, 12), (16, 18), (12, 20), (8, 18)], (128, 120, 104, 255))
    # 紧箍金环
    c.hline(6, 17, 8, GOLD)
    c.rect(10, 7, 4, 2, GOLD_D)
    c.px(11, 7, WHITE)
    # 青苔斑与裂纹
    c.rect(14, 5, 3, 2, moss)
    c.px(16, 7, moss)
    c.line(7, 6, 9, 10, OUTLINE, 1)
    c.line(15, 14, 17, 18, OUTLINE, 1)
    # 幽金火眼
    _eyes_pair(c, 8, 13, 12, GOLD, WHITE, 3, 2)
    # 嘴角
    c.hline(9, 14, 17, stone_d)
    c.px(10, 17, OUTLINE)
    c.px(13, 17, OUTLINE)
    return c


def _long_wang_san_tai_zi() -> Canvas:
    """龙王三太子：金鳞龙冠、玉白俊面、红珠印、海蓝龙须。"""
    c = Canvas(FRAME, FRAME)
    jade_skin = (232, 224, 212, 255)
    royal = (36, 94, 176, 255)
    aqua = (108, 216, 232, 255)
    # 金龙双角冠
    c.line(8, 7, 5, 3, GOLD, 2)
    c.line(15, 7, 18, 3, GOLD, 2)
    c.blob([(12, 4), (17, 6), (18, 10), (6, 10), (7, 6)], GOLD)
    c.rect(11, 5, 2, 3, RED)
    c.px(11, 5, RED_HI)
    # 蓝金长发
    c.rect(4, 10, 4, 10, royal)
    c.rect(16, 10, 4, 10, royal)
    c.line(6, 11, 5, 19, aqua, 1)
    c.line(17, 11, 18, 19, aqua, 1)
    # 面容
    c.blob([(12, 9), (16, 11), (16, 17), (12, 20), (8, 17), (8, 11)], jade_skin)
    # 额心火珠印
    c.rect(11, 10, 2, 2, RED)
    # 锐目
    _eyes_pair(c, 8, 13, 13, aqua, WHITE, 3, 2)
    # 龙领甲
    c.blob([(6, 18), (12, 21), (18, 18), (17, 21), (7, 21)], GOLD)
    c.hline(10, 13, 17, (176, 116, 108, 255))
    return c


def _wan_nian_bing_po() -> Canvas:
    """万年冰魄：菱形玄冰晶冠、冷白无面灵体、青蓝冰核瞳。"""
    c = Canvas(FRAME, FRAME)
    ice = (158, 224, 248, 255)
    ice_hi = (232, 248, 255, 255)
    ice_d = (86, 152, 204, 255)
    # 辐射冰晶簇
    c.blob([(12, 2), (14, 7), (10, 7)], ice_hi)
    c.blob([(4, 6), (8, 9), (6, 12)], ice)
    c.blob([(20, 6), (18, 12), (16, 9)], ice)
    c.blob([(5, 18), (9, 16), (8, 21)], ice_d)
    c.blob([(19, 18), (16, 21), (15, 16)], ice_d)
    # 主菱形冰魄体
    c.blob([(12, 4), (18, 11), (12, 21), (6, 11)], ice)
    c.blob([(12, 6), (16, 11), (12, 18), (8, 11)], ice_hi)
    c.line(12, 4, 18, 11, ice_d, 1)
    c.line(12, 21, 18, 11, ice_d, 1)
    # 寒核双瞳
    _eyes_pair(c, 8, 13, 11, (32, 92, 174, 255), ice_hi, 3, 2)
    c.px(9, 11, WHITE)
    c.px(14, 11, WHITE)
    c.rect(11, 14, 2, 3, (96, 204, 244, 255))
    c.px(11, 15, WHITE)
    return c


def _han_yuan_jun() -> Canvas:
    """寒渊君：玄紫冥冕、暗渊幽面、冰紫冷瞳、玄金骨角。"""
    c = Canvas(FRAME, FRAME)
    abyss = (62, 38, 92, 255)
    abyss_hi = (108, 72, 152, 255)
    abyss_d = (36, 22, 56, 255)
    ice_glow = (146, 220, 255, 255)
    # 骨质弯角
    c.line(6, 9, 3, 3, abyss_hi, 2)
    c.line(17, 9, 20, 3, abyss_hi, 2)
    c.px(3, 3, ice_glow)
    c.px(20, 3, ice_glow)
    # 玄金冥冠
    c.rect(6, 6, 12, 3, GOLD_D)
    c.rect(10, 3, 4, 4, GOLD)
    c.px(11, 4, ice_glow)
    c.px(12, 4, ice_glow)
    # 高领披风与幽面
    c.blob([(4, 12), (8, 9), (16, 9), (20, 12), (19, 21), (5, 21)], abyss)
    c.blob([(12, 9), (16, 11), (15, 18), (9, 18), (8, 11)], abyss_d)
    c.line(6, 10, 6, 19, abyss_hi, 1)
    c.line(17, 10, 17, 19, abyss_hi, 1)
    # 冰紫冷瞳
    _eyes_pair(c, 8, 13, 12, ice_glow, WHITE, 3, 2)
    # 寒雾面纹
    c.hline(9, 14, 16, abyss_hi)
    c.line(12, 15, 12, 20, GOLD_D, 1)
    c.rect(5, 17, 3, 4, abyss_hi)
    c.rect(16, 17, 3, 4, abyss_hi)
    c.hline(7, 10, 20, GOLD_D)
    c.hline(13, 16, 20, GOLD_D)
    return c


def _tian_fa_shi() -> Canvas:
    """天罚使：紫金雷环、雷纹兜帽、三眼电瞳。"""
    c = Canvas(FRAME, FRAME)
    robe = (106, 66, 164, 255)
    robe_hi = (162, 120, 224, 255)
    bolt = (242, 232, 108, 255)
    # 背后悬浮雷环
    c.ellipse(12, 11, 9.5, 9.0, robe_hi)
    c.ellipse(12, 11, 7.8, 7.4, OUTLINE)
    # 四向电芒
    c.rect(11, 2, 2, 2, bolt)
    c.rect(2, 10, 2, 2, bolt)
    c.rect(20, 10, 2, 2, bolt)
    # 尖顶兜帽
    c.blob([(12, 3), (18, 10), (19, 20), (5, 20), (6, 10)], robe)
    c.blob([(12, 4), (16, 9), (8, 9)], robe_hi)
    # 阴影面庞
    c.blob([(12, 8), (16, 11), (15, 18), (9, 18), (8, 11)], (42, 28, 66, 255))
    # 雷纹额天眼 + 双电目
    c.rect(11, 9, 2, 2, bolt)
    c.px(11, 9, WHITE)
    _eyes_pair(c, 8, 13, 12, bolt, WHITE, 3, 2)
    # 金边领纹
    c.line(7, 17, 12, 20, GOLD, 2)
    c.line(16, 17, 12, 20, GOLD, 2)
    return c


def _xuan_ming() -> Canvas:
    """上古巨兽·玄冥：玄青龟蛇巨兽首、骨质棱脊、寒雾吐息。"""
    c = Canvas(FRAME, FRAME)
    shell = (64, 98, 136, 255)
    shell_hi = (122, 168, 208, 255)
    shell_d = (38, 62, 92, 255)
    frost = (182, 232, 252, 255)
    # 骨质角脊
    c.blob([(4, 10), (6, 4), (10, 8)], shell_hi)
    c.blob([(20, 10), (18, 4), (14, 8)], shell_hi)
    c.rect(11, 3, 2, 4, frost)
    # 宽阔玄武巨首
    c.blob([(12, 6), (19, 9), (21, 14), (18, 20), (6, 20), (3, 14), (5, 9)], shell)
    c.blob([(12, 7), (17, 10), (16, 15), (8, 15), (7, 10)], shell_hi)
    # 龟甲额纹
    c.rect(9, 8, 6, 3, shell_d)
    c.vline(12, 7, 12, shell_d)
    # 古金巨瞳
    _eyes_pair(c, 6, 15, 11, GOLD, WHITE, 3, 2)
    # 厚重腭骨与寒气
    c.rect(6, 15, 12, 5, shell_d)
    c.hline(7, 16, 17, frost)
    c.px(8, 18, WHITE)
    c.px(12, 19, frost)
    c.px(15, 18, WHITE)
    return c


def _ju_ling_shen() -> Canvas:
    """巨灵神：威武金盔虎面、双翅盔耳、浓眉怒髯、额中神印。"""
    c = Canvas(FRAME, FRAME)
    gold_hi = (252, 228, 134, 255)
    skin = (188, 122, 92, 255)
    beard = (62, 48, 44, 255)
    # 金盔双翅耳
    c.blob([(2, 7), (6, 8), (6, 14), (3, 13)], GOLD)
    c.blob([(22, 7), (18, 8), (18, 14), (21, 13)], GOLD)
    # 金色兜鍪
    c.blob([(12, 2), (17, 5), (18, 10), (6, 10), (7, 5)], GOLD)
    c.rect(10, 2, 4, 4, gold_hi)
    c.rect(11, 6, 2, 3, RED)
    # 宽阔虎面
    c.blob([(6, 10), (18, 10), (19, 17), (16, 21), (8, 21), (5, 17)], skin)
    # 浓眉与怒目
    c.hline(7, 10, 11, beard)
    c.hline(13, 16, 11, beard)
    _eyes_pair(c, 7, 14, 12, WHITE, RED, 3, 2)
    # 额中金印
    c.px(11, 11, GOLD)
    c.px(12, 11, gold_hi)
    # 虎髯与咆哮口
    c.blob([(6, 16), (12, 15), (18, 16), (17, 21), (7, 21)], beard)
    c.rect(9, 17, 6, 2, OUTLINE)
    c.hline(10, 13, 17, WHITE)
    c.px(10, 18, WHITE)
    c.px(13, 18, WHITE)
    return c


def _xue_hai_xiu_luo_wang() -> Canvas:
    """血海修罗王：三目血面修罗、双曲血金魔角、獠牙怒相、赤焰冠冕。"""
    c = Canvas(FRAME, FRAME)
    blood = (178, 34, 40, 255)
    blood_hi = (232, 76, 68, 255)
    blood_d = (98, 18, 26, 255)
    # 弯角
    c.line(7, 7, 3, 3, GOLD_D, 2)
    c.line(16, 7, 20, 3, GOLD_D, 2)
    c.px(3, 3, GOLD)
    c.px(20, 3, GOLD)
    # 血焰额冠
    c.blob([(12, 3), (16, 6), (17, 10), (7, 10), (8, 6)], blood_d)
    c.rect(11, 4, 2, 4, GOLD)
    # 威武修罗面
    c.blob([(12, 6), (18, 9), (19, 16), (15, 21), (9, 21), (5, 16), (6, 9)], blood)
    c.blob([(12, 8), (16, 10), (15, 15), (9, 15), (8, 10)], blood_hi)
    # 额间竖目 + 金红怒眼
    c.rect(11, 8, 2, 3, GOLD)
    c.px(11, 9, WHITE)
    _eyes_pair(c, 7, 14, 12, GOLD, WHITE, 3, 2)
    # 黑铁颊饰与咆哮獠牙
    c.rect(4, 13, 2, 5, INK)
    c.rect(18, 13, 2, 5, INK)
    c.rect(8, 16, 8, 4, blood_d)
    c.rect(9, 17, 6, 2, OUTLINE)
    c.rect(9, 17, 2, 2, WHITE)
    c.rect(13, 17, 2, 2, WHITE)
    return c


def _tai_qing_lu_ling() -> Canvas:
    """太清炉灵：紫金青铜八卦炉冠、紫炎鬓火、炽白双目与丹火口。"""
    c = Canvas(FRAME, FRAME)
    violet = (158, 86, 208, 255)
    violet_hi = (218, 158, 246, 255)
    bronze = (176, 118, 62, 255)
    fire = (255, 164, 54, 255)
    # 炉灵紫焰背冠
    c.blob([(12, 2), (17, 6), (21, 10), (19, 17), (12, 21), (5, 17), (3, 10), (7, 6)], violet)
    c.blob([(12, 3), (16, 7), (18, 11), (12, 17), (6, 11), (8, 7)], violet_hi)
    # 青铜炉面与双耳
    c.rect(3, 11, 3, 5, GOLD)
    c.rect(18, 11, 3, 5, GOLD)
    c.blob([(7, 7), (17, 7), (18, 16), (15, 20), (9, 20), (6, 16)], bronze)
    c.hline(7, 16, 8, GOLD)
    # 额心八卦太清印
    c.rect(10, 9, 4, 2, INK)
    c.px(11, 9, WHITE)
    c.px(12, 10, fire)
    # 炽白丹火眼
    _eyes_pair(c, 8, 13, 12, fire, WHITE, 3, 2)
    # 炉口赤金丹焰
    c.rect(9, 16, 6, 3, INK)
    c.rect(10, 16, 4, 2, fire)
    c.px(11, 16, WHITE)
    c.px(12, 16, WHITE)
    return c


def _pan_si_da_xian() -> Canvas:
    """盘丝大仙：幽紫蛛冠、八目赤紫鬼瞳、白丝鬓影与毒牙。"""
    c = Canvas(FRAME, FRAME)
    violet = (146, 68, 168, 255)
    violet_hi = (212, 134, 232, 255)
    violet_d = (78, 36, 96, 255)
    silk = (232, 226, 240, 255)
    # 蛛腿发冠
    c.line(7, 8, 3, 4, INK, 2)
    c.line(16, 8, 20, 4, INK, 2)
    c.line(6, 13, 3, 10, INK, 2)
    c.line(17, 13, 20, 10, INK, 2)
    # 幽紫仙面
    c.blob([(12, 5), (17, 8), (18, 15), (12, 21), (6, 15), (7, 8)], violet)
    c.blob([(12, 6), (16, 9), (15, 14), (9, 14), (8, 9)], violet_hi)
    # 额间四副眼 + 双主赤瞳
    c.px(9, 8, RED); c.px(14, 8, RED)
    c.px(11, 7, RED_HI); c.px(12, 7, RED_HI)
    _eyes_pair(c, 7, 14, 11, RED, WHITE, 3, 2)
    # 银丝垂鬓与紫唇毒牙
    c.line(6, 14, 5, 20, silk, 1)
    c.line(17, 14, 18, 20, silk, 1)
    c.rect(9, 16, 6, 3, violet_d)
    c.px(10, 17, WHITE); c.px(13, 17, WHITE)
    return c


def _kun_peng_can_ling() -> Canvas:
    """鲲鹏残灵：苍青金翼神鸟首、星辉羽冠、玄青灵眸。"""
    c = Canvas(FRAME, FRAME)
    aqua = (112, 206, 204, 255)
    aqua_hi = (196, 242, 238, 255)
    deep = (48, 102, 128, 255)
    # 展翼羽冠
    c.blob([(2, 8), (7, 6), (8, 13), (3, 15)], aqua)
    c.blob([(22, 8), (17, 6), (16, 13), (21, 15)], aqua)
    c.blob([(12, 2), (16, 6), (8, 6)], GOLD)
    # 苍青鲲鹏首
    c.blob([(12, 5), (17, 9), (17, 16), (12, 21), (7, 16), (7, 9)], aqua)
    c.blob([(12, 6), (15, 9), (15, 14), (9, 14), (9, 9)], aqua_hi)
    # 灵瞳
    _eyes_pair(c, 8, 13, 11, deep, WHITE, 3, 2)
    # 金喙
    c.blob([(9, 14), (15, 14), (12, 20)], GOLD)
    c.line(10, 15, 12, 18, GOLD_D, 1)
    c.px(11, 14, WHITE)
    return c


def _gui_xu_xuan_gui() -> Canvas:
    """归墟玄龟：沧海古龟巨首、碧玉漩涡额印、厚甲棱冠与金绿深海瞳。"""
    c = Canvas(FRAME, FRAME)
    jade = (44, 148, 142, 255)
    jade_hi = (118, 218, 204, 255)
    shell = (28, 84, 92, 255)
    # 背甲拱冠
    c.blob([(3, 13), (6, 4), (12, 3), (18, 4), (21, 13), (19, 19), (5, 19)], shell)
    c.hline(7, 16, 5, GOLD_D)
    # 玄龟首
    c.blob([(12, 7), (18, 10), (19, 16), (15, 21), (9, 21), (5, 16), (6, 10)], jade)
    c.blob([(12, 8), (16, 11), (15, 15), (9, 15), (8, 11)], jade_hi)
    # 归墟旋涡额印
    c.rect(10, 8, 4, 3, shell)
    c.px(11, 9, WHITE); c.px(12, 9, GOLD)
    # 古金瞳
    _eyes_pair(c, 7, 14, 12, GOLD, WHITE, 3, 2)
    # 勾喙重颌
    c.rect(8, 16, 8, 4, shell)
    c.blob([(10, 16), (14, 16), (12, 19)], jade_hi)
    return c


def _jiu_tian_lei_zun() -> Canvas:
    """九天雷尊：紫霄金雷帝冕、雷鼓光轮、炽金雷瞳与紫电神髯。"""
    c = Canvas(FRAME, FRAME)
    violet = (128, 72, 206, 255)
    violet_hi = (196, 146, 252, 255)
    bolt = (252, 232, 108, 255)
    face = (224, 208, 236, 255)
    # 背后雷鼓光轮
    c.ellipse(12, 12, 9.6, 9.6, violet)
    c.ellipse(12, 12, 7.8, 7.8, OUTLINE)
    c.rect(11, 2, 2, 2, bolt); c.rect(3, 7, 2, 2, bolt); c.rect(19, 7, 2, 2, bolt)
    # 紫金帝冕
    c.blob([(7, 9), (8, 3), (12, 2), (16, 3), (17, 9)], GOLD)
    c.rect(11, 4, 2, 4, violet_hi)
    # 威严神面
    c.blob([(7, 9), (17, 9), (17, 17), (12, 21), (7, 17)], face)
    c.rect(11, 9, 2, 3, bolt)
    _eyes_pair(c, 8, 13, 12, bolt, WHITE, 3, 2)
    # 紫电长髯
    c.blob([(6, 16), (12, 15), (18, 16), (16, 21), (8, 21)], violet_hi)
    c.vline(12, 16, 20, bolt)
    return c


BOSS_DRAWERS = {
    "chi_tong_mo_lang": _chi_tong_mo_lang,
    "jian_zhong_shou_ling": _jian_zhong_shou_ling,
    "you_gu_chi_long": _you_gu_chi_long,
    "di_xin_huo_lin": _di_xin_huo_lin,
    "zhen_shou_jiang": _zhen_shou_jiang,
    "shou_ta_jin_gang": _shou_ta_jin_gang,
    "xin_yuan_shi_xiang": _xin_yuan_shi_xiang,
    "long_wang_san_tai_zi": _long_wang_san_tai_zi,
    "wan_nian_bing_po": _wan_nian_bing_po,
    "han_yuan_jun": _han_yuan_jun,
    "tian_fa_shi": _tian_fa_shi,
    "xuan_ming": _xuan_ming,
    "ju_ling_shen": _ju_ling_shen,
    "xue_hai_xiu_luo_wang": _xue_hai_xiu_luo_wang,
    "tai_qing_lu_ling": _tai_qing_lu_ling,
    "pan_si_da_xian": _pan_si_da_xian,
    "kun_peng_can_ling": _kun_peng_can_ling,
    "gui_xu_xuan_gui": _gui_xu_xuan_gui,
    "jiu_tian_lei_zun": _jiu_tian_lei_zun,
}


def render(boss_id: str):
    c = BOSS_DRAWERS[boss_id]()
    for _ in range(3):
        c.seal_holes(2)
        solid = c.a[..., 3] > 0
        thin = thin_cavities(solid | outline_ring(solid), 2)
        if not thin:
            break
        for comp in thin:
            fill_region(c, comp)
    return finish(c, OUTLINE, light=1.06, dark=0.88, bottom=0.92)


def boss_ids() -> list[str]:
    with open(os.path.join(ROOT, "data", "enemies.json"), encoding="utf-8") as f:
        enemies = json.load(f)
    return sorted(k for k, v in enemies.items() if "boss" in v.get("flags", []))


def iter_assets() -> list[dict]:
    ids = boss_ids()
    return [{"group": "boss_icons", "frame": (FRAME, FRAME), "anchor": (12, 22),
             "air_ok": set(ids),
             "states": {bid: [render(bid)] for bid in ids}}]


def main():
    ids = boss_ids()
    missing = [bid for bid in ids if bid not in BOSS_DRAWERS]
    if missing:
        raise KeyError(f"未覆盖的 Boss 图标: {missing}")
    images = [render(bid) for bid in ids]
    os.makedirs(OUT_DIR, exist_ok=True)
    entries = {}
    for i, (bid, img) in enumerate(zip(ids, images)):
        save_png(img, os.path.join(OUT_DIR, f"boss_{bid}.png"))
        entries[bid] = {"col": i % COLS, "row": i // COLS}
    atlas = sheet(images, FRAME, FRAME, COLS)
    save_png(atlas, os.path.join(OUT_DIR, "boss_icons_sheet.png"))
    manifest = {
        "generator": "tools/pixelart/boss_icon_sprites.py",
        "frame_size": FRAME,
        "sheet": "boss_icons_sheet.png",
        "sheet_cols": COLS,
        "sheet_rows": (len(ids) + COLS - 1) // COLS,
        "bosses": entries,
    }
    with open(os.path.join(OUT_DIR, "manifest.json"), "w", encoding="utf-8") as f:
        json.dump(manifest, f, ensure_ascii=False, indent=2, sort_keys=True)
        f.write("\n")
    os.makedirs(PREVIEW_DIR, exist_ok=True)
    save_png(preview(atlas, scale=6, fw=FRAME, fh=FRAME), os.path.join(PREVIEW_DIR, "boss_icons_preview.png"))
    print(f"[pixelart] {len(ids)} Boss 头像 → {os.path.relpath(OUT_DIR, ROOT)}")


if __name__ == "__main__":
    main()
