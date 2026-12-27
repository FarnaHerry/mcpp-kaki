"""全能力图标生成器：data/abilities.json 的每个 id 都有独立 16×16 像素图标。

产出：assets/textures/abilities/ability_<id>.png、ability_sheet.png (6×4)、manifest.json；
docs/art/ability_preview.png 为 ×8 预览。图标顺序按 id 排序，manifest 记录格子坐标。
确定性：同参数重跑 bit-identical；可用 validate.py --module ability_icon_sprites 校验。
"""

from __future__ import annotations

import json
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

from pixel_lib import Canvas, fill_region, finish, outline_ring, preview, save_png, sheet, thin_cavities  # noqa: E402

FRAME = 16
COLS = 6
ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
OUT_DIR = os.path.join(ROOT, "assets", "textures", "abilities")
PREVIEW_DIR = os.path.join(ROOT, "docs", "art")

OUTLINE = (30, 27, 43, 255)

PALETTE = {
    ".": None,
    # 白/云/银
    "W": (248, 249, 245, 255),
    "L": (214, 224, 236, 255),
    "S": (166, 182, 200, 255),
    "s": (108, 122, 142, 255),
    "d": (68, 76, 94, 255),
    # 金/琥珀
    "A": (255, 238, 152, 255),
    "G": (244, 198, 78, 255),
    "g": (198, 140, 40, 255),
    "K": (136, 88, 26, 255),
    # 青/天蓝/风
    "T": (194, 244, 246, 255),
    "C": (92, 204, 224, 255),
    "c": (48, 138, 178, 255),
    "B": (76, 118, 208, 255),
    # 翡翠/灵玉
    "J": (122, 218, 160, 255),
    "j": (58, 152, 108, 255),
    "Q": (204, 244, 216, 255),
    # 紫/星/雷/玄
    "V": (176, 112, 224, 255),
    "v": (110, 58, 162, 255),
    "N": (54, 56, 108, 255),
    "n": (38, 38, 74, 255),
    # 朱红/粉莲/革
    "R": (224, 78, 66, 255),
    "r": (152, 42, 44, 255),
    "M": (242, 152, 178, 255),
    "E": (174, 112, 62, 255),
    "e": (118, 70, 38, 255),
}


def _grid(c: Canvas, rows: list[str], ox: int = 2, oy: int = 2) -> None:
    if len(rows) != 12 or any(len(r) != 12 for r in rows):
        raise ValueError("图标网格必须为 12×12（保留 1px 描边 + 1px 透明边距）")
    for y, row in enumerate(rows):
        for x, ch in enumerate(row):
            col = PALETTE[ch]
            if col is not None:
                c.px(ox + x, oy + y, col)


# 22 项能力：全部 12×12 落在 [2..13]，描边后严格在 [1..14]
GRIDS: dict[str, list[str]] = {
    # 1. dash（冲刺）：水平突进青白箭锋 + 疾风尾迹
    "dash": [
        "............",
        "......CC....",
        "..cccCTWC...",
        ".CCCCCCWWC..",
        "cTTTWWWWWWC.",
        "cCCCWWWWWWWC",
        "cCCCWWWWWWWC",
        "cTTTWWWWWWC.",
        ".CCCCCCWWC..",
        "..cccCTWC...",
        "......CC....",
        "............",
    ],
    # 2. double_jump（二段跳）：清晰 L 形皮靴 + 双层青白羽翼 + 踏空云弧
    "double_jump": [
        ".WW.........",
        ".WTTW...ee..",
        "..WTTW.EEEE.",
        "...WTCCEEEE.",
        "..WTTCcEEEe.",
        "...ccEEEEEe.",
        "....gGGGGEEe",
        "...gGGGGGGee",
        "............",
        "..cTTTTTTc..",
        ".cTTWWWWTTc.",
        "..cccccccc..",
    ],
    # 3. air_dash（空中冲刺）：斜上飞翼箭掠 + 双道青风痕
    "air_dash": [
        "......CCCCC.",
        ".....CWWWWC.",
        "....CTTWWWC.",
        "...CTTWWTWC.",
        "..CCCWWTCWC.",
        "..CCWWTC.CC.",
        ".cCWWTC..CC.",
        ".cWWTC......",
        ".cTTC..ccc..",
        "..cc..CTTTc.",
        ".....cTTc...",
        "............",
    ],
    # 4. short_flight（短暂飞行）：斜升青银飞剑 + 金柄 + 流动灵风
    "short_flight": [
        "........CCC.",
        ".......CWWC.",
        "......CTWWC.",
        ".....CTWWc..",
        "....CTWWc...",
        "...CTWWc....",
        "..gGWWc..TT.",
        ".ggGGc.cTTc.",
        "..gGKg.cc...",
        ".KGGgg......",
        "KGG.........",
        ".KK.........",
    ],
    # 5. glide（滑翔）：翠碧飘逸 S 型滑翔长绸带
    "glide": [
        "............",
        ".jjJJJJJjj..",
        "jJQQQQQQJJj.",
        "jJQWWQQJJjj.",
        ".jjJJJJj....",
        "...ccTTc....",
        "...cTWWTTc..",
        "....cTTTTTc.",
        ".....ccTTWWc",
        "......ccTTT.",
        "........ccc.",
        "............",
    ],
    # 6. free_flight（自主飞行）：金辉穹环 + 舒展白青双翼
    "free_flight": [
        "...gAAAAg...",
        "..gGG..GGg..",
        "W..gG..Gg..W",
        "WW..cTTc..WW",
        "TWW.TWWTTWWT",
        "TTWCTWWWCTTW",
        ".cTTWWWWTTc.",
        "..ccTTTTcc..",
        "...gGWWGg...",
        "..gGAAAAAg..",
        "...gGGGGg...",
        "............",
    ],
    # 7. soul_exit（元婴出窍）：玉白盘坐灵婴 + 金辉顶光 + 翡翠莲座
    "soul_exit": [
        ".....AA.....",
        "....AWWA....",
        "...QQQQQQ...",
        "...QWQWQQ...",
        "...QQQQQQ...",
        "....gAAg....",
        "..QQWWWWQQ..",
        "..QTTWWTTQ..",
        ".cTTTTTTTTc.",
        ".jJJQWWQJJj.",
        "..jJJJJJJj..",
        "...jjjjjj...",
    ],
    # 8. domain（领域展开）：青玉八卦阵盘 + 四角阵节点 + 灵心
    "domain": [
        ".CC.gGGg.CC.",
        "CTTGGjjGGTTC",
        ".CgJCCCCJgc.",
        ".GJCTWWTCJG.",
        "gGJCWAAWCJGg",
        "gJCTWAAWTCJg",
        "gJCTWAAWTCJg",
        "gGJCWAAWCJGg",
        ".GJCTWWTCJG.",
        ".CgJCCCCJgc.",
        "CTTGGjjGGTTC",
        ".CC.gGGg.CC.",
    ],
    # 9. spirit_travel（神游太虚）：玄紫星幕 + 璀璨四芒星彗尾
    "spirit_travel": [
        "...nnnnnn...",
        "..nNNVVNNn..",
        ".nNNVAAWNNn.",
        ".nNVWWWWVnn.",
        "nNNAWWWWANNn",
        "nNVWWWWWVNNn",
        "nNNCVWWVCNnn",
        ".nCCcVVnNNn.",
        ".cTTcNNVNNn.",
        ".cTTcVVNNn..",
        "..ccNNNNn...",
        "...nnnnn....",
    ],
    # 10. spirit_sense（神识扫描）：横向靛青法眼 + 金瞳 + 两侧扫描弧波
    "spirit_sense": [
        "............",
        "....cccc....",
        "..cCTTTCTTc.",
        ".cC.CWGGWC.c",
        "cC.TWGAAWT.C",
        "cC.TWWAAWT.C",
        "cC.TWGAAWT.C",
        ".cC.CWGGWC.c",
        "..cCTTTCTTc.",
        "....cccc....",
        "............",
        "............",
    ],
    # 11. void_shift（虚实转换）：对称玄墨/玉白阴阳太极盘
    "void_shift": [
        "...sSSSSs...",
        "..SWWWWNNS..",
        ".SWWWNNNNNS.",
        ".SWWWNNWNNS.",
        "SWWWNNNNNNNS",
        "SWWWNNNNNNNS",
        "SWWWWWWNNNNS",
        "SWWWWWWNWNNS",
        ".sWWWNWWWNs.",
        ".sWWWNWWNNs.",
        "..sWWNNNNs..",
        "...sSSSSs...",
    ],
    # 12. cloud_flight（腾云驾雾）：三瓣祥瑞筋斗云 + 金边 + 云卷尾
    "cloud_flight": [
        "............",
        "....gGGGGg..",
        "...gGWWWWGg.",
        ".gGgWWWWWWGg",
        "gGWWWWWWWWGG",
        "gGWWLWWWWWWG",
        ".gCCLLLLLCCG",
        "gGCCCLLLCCCG",
        ".ggCCCCCCgg.",
        "...gggggg...",
        "............",
        "............",
    ],
    # 13. giant_form（法天象地）：赤金巨神法相 + 金冠/暗颈对比 + 宽肩双柱
    "giant_form": [
        "...gAAAAg...",
        "..gGGWWGGg..",
        "...gGAAgG...",
        "...rRWWrr...",
        "..GggggggG..",
        "GGgRRRRRRgGG",
        "GGRRGGGGGRRG",
        "gGRRAAAAARRg",
        "..rRRRRRRr..",
        "..rRR..RRr..",
        "..rRR..RRr..",
        "..gGG..GGg..",
    ],
    # 14. dao_domain（道域展开）：紫金大道莲环 + 粉金莲瓣尖 + 白金道心
    "dao_domain": [
        "....MggM....",
        "..MvvGGvvM..",
        ".MvGGAAgGvM.",
        "MvGGAWWAGGvM",
        "vGGWWAAWWGGv",
        "gGAWAGGAWAGg",
        "gGAWAGGAWAGg",
        "vGGWWAAWWGGv",
        "MvGGAWWAGGvM",
        ".MvGGAAgGvM.",
        "..MvvGGvvM..",
        "....MggM....",
    ],
    # 15. myriad_avatars（化身千万）：对称三身——金白主身 + 青紫分身
    "myriad_avatars": [
        ".....AA.....",
        "....AWWA....",
        ".cc.AWWA.vv.",
        "cCCcGGGGvVVv",
        "cCCcGWWGvVVv",
        ".cc.GWWG.vv.",
        "cCCcGGGGvVVv",
        "cCCcGGGGvVVv",
        "cCCcGggGvVVv",
        ".cc.GG.G.vv.",
        "....gg.g....",
        "............",
    ],
    # 16. wall_cling（攀墙）：右侧暗灰岩壁 + 清晰三指弯曲精钢抓爪
    "wall_cling": [
        "........dSSd",
        "........dSSd",
        "...SSS..dSSd",
        "..SSLLS.dSSd",
        ".gGL..SSdSSd",
        "gGLL....dSSd",
        "gGLLSS..dSSd",
        ".gGL..SSdSSd",
        "..SSLLS.dSSd",
        "...SSS..dSSd",
        "........dSSd",
        "........dSSd",
    ],
    # 17. storage_ring（纳戒）：玄金戒环 + 璀璨空间青蓝宝石
    "storage_ring": [
        "....cTTc....",
        "...CTWWTC...",
        "...CTWWTC...",
        "...cCTTTc...",
        "..gGAAAAAg..",
        ".gGGnnnnGGg.",
        "gGGnnNNnnGGg",
        "gGnn....nnGg",
        "gGnn....nnGg",
        ".gGGnnnnGGg.",
        "..gGGGGGGg..",
        "...gggggg...",
    ],
    # 18. spirit_vision（灵视）：杏仁形翠玉灵目 + 竖瞳灵辉 + 金睑
    "spirit_vision": [
        "............",
        "....gGGg....",
        "..gJQQQQJg..",
        ".jJQWJJWQJj.",
        "jJQQWAAWQQJj",
        "jJQWJWWJWQJj",
        "jJQWJWWJWQJj",
        "jJQQWAAWQQJj",
        ".jJQWJJWQJj.",
        "..jJjjjjJj..",
        "....jjjj....",
        "............",
    ],
    # 19. unity_form（形神合一）：朱金肉身珠 + 青白元神珠 + 金环交融
    "unity_form": [
        "......cTTc..",
        ".....cTWWTC.",
        ".....cTTTTC.",
        "....g.cCCc..",
        "...gGg......",
        ".rRAAgG.....",
        "rRWWWWg.....",
        "rRARRgg.....",
        "rRrrR.......",
        ".rrr........",
        "............",
        "............",
    ],
    # 20. merit_halo（功德金光）：八方金芒功德日轮 + 玉白内环
    "merit_halo": [
        ".....AA.....",
        ".A..gGGg..A.",
        "..gGAAAAGg..",
        "..GAWWWWAG..",
        ".gGAWAAWAGg.",
        "AGAWAAAAWAGA",
        "AGAWAAAAWAGA",
        ".gGAWAAWAGg.",
        "..GAWWWWAG..",
        "..gGAAAAGg..",
        ".A..gGGg..A.",
        ".....AA.....",
    ],
    # 21. tribulation_immunity（三灾免疫）：青金护体宝伞 + 右侧折线紫雷
    "tribulation_immunity": [
        "....gGGg..VV",
        "..gGAAAAGgV.",
        ".gGCCCCCCgVV",
        "gGCTWWWWTC.V",
        "gGCgGAAgGC..",
        "ggGGGGGGGGgg",
        ".....GG.....",
        ".....gg.....",
        ".....gG.....",
        ".....gG.....",
        "...ggGG.....",
        "....ggg.....",
    ],
    # 22. golden_body（金身护体）：璀璨不灭金身盾甲 + 白金斜光 + 内棱
    "golden_body": [
        ".KKKKKKKKKK.",
        "KgAAAAAAAAgK",
        "KgGWWAAAAggK",
        "KgGGWWGGGggK",
        "KgGGGWWGGggK",
        "KgGGGGWWGggK",
        ".KgGGGWWggK.",
        ".KgGGGGGGgK.",
        "..KgGGGGgK..",
        "...KgGGgK...",
        "....KggK....",
        ".....KK.....",
    ],
}


def draw_icon(ability_id: str) -> Canvas:
    if ability_id not in GRIDS:
        raise KeyError(f"未覆盖的能力图标: {ability_id}")
    c = Canvas(FRAME, FRAME)
    _grid(c, GRIDS[ability_id], ox=2, oy=2)
    return c


def render(ability_id: str):
    c = draw_icon(ability_id)
    for _ in range(3):
        c.seal_holes(2)
        solid = c.a[..., 3] > 0
        thin = thin_cavities(solid | outline_ring(solid), 2)
        if not thin:
            break
        for comp in thin:
            fill_region(c, comp)
    return finish(c, OUTLINE, light=1.06, dark=0.88, bottom=0.92)


def ability_ids() -> list[str]:
    with open(os.path.join(ROOT, "data", "abilities.json"), encoding="utf-8") as f:
        return sorted(row["id"] for row in json.load(f))


def iter_assets() -> list[dict]:
    ids = ability_ids()
    return [{"group": "abilities", "frame": (FRAME, FRAME), "anchor": (8, 15),
             "air_ok": set(ids),
             "states": {aid: [render(aid)] for aid in ids}}]


def main():
    ids = ability_ids()
    images = [render(aid) for aid in ids]
    os.makedirs(OUT_DIR, exist_ok=True)
    entries = {}
    for i, (aid, img) in enumerate(zip(ids, images)):
        save_png(img, os.path.join(OUT_DIR, f"ability_{aid}.png"))
        entries[aid] = {"col": i % COLS, "row": i // COLS}
    atlas = sheet(images, FRAME, FRAME, COLS)
    save_png(atlas, os.path.join(OUT_DIR, "ability_sheet.png"))
    manifest = {
        "generator": "tools/pixelart/ability_icon_sprites.py",
        "frame_size": FRAME,
        "sheet": "ability_sheet.png",
        "sheet_cols": COLS,
        "sheet_rows": (len(ids) + COLS - 1) // COLS,
        "abilities": entries,
    }
    with open(os.path.join(OUT_DIR, "manifest.json"), "w", encoding="utf-8") as f:
        json.dump(manifest, f, ensure_ascii=False, indent=2, sort_keys=True)
        f.write("\n")
    os.makedirs(PREVIEW_DIR, exist_ok=True)
    save_png(preview(atlas, scale=8, fw=FRAME, fh=FRAME), os.path.join(PREVIEW_DIR, "ability_preview.png"))
    print(f"[pixelart] {len(ids)} 能力图标 → {os.path.relpath(OUT_DIR, ROOT)}")


if __name__ == "__main__":
    main()
