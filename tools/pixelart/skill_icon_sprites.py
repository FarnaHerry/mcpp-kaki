"""全技能图标生成器：data/skills.json 的每个 id 都有独立 16×16 像素图标。

产出：assets/textures/skills/skill_<id>.png、skill_sheet.png (5×5)、manifest.json；
docs/art/skill_preview.png 为 ×8 预览。图标顺序按 id 排序，manifest 记录格子坐标。
确定性：同参数重跑 bit-identical；可用 validate.py --module skill_icon_sprites 校验。
"""

from __future__ import annotations

import json
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

from pixel_lib import Canvas, fill_region, finish, outline_ring, preview, save_png, sheet, thin_cavities  # noqa: E402

FRAME = 16
COLS = 5
ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
OUT_DIR = os.path.join(ROOT, "assets", "textures", "skills")
PREVIEW_DIR = os.path.join(ROOT, "docs", "art")
OUTLINE = (24, 21, 36, 255)

# 统一仙侠调色板（每色带高光/主色/暗部，保证 16×16 小尺寸清晰可读）
PALETTE: dict[str, tuple[int, int, int, int]] = {
    ".": (0, 0, 0, 0),
    # 中性 / 金属 / 白
    "W": (248, 250, 246, 255),  # 纯白高光
    "S": (200, 212, 224, 255),  # 银白
    "M": (128, 142, 162, 255),  # 钢灰
    "D": (66, 72, 92, 255),     # 玄铁深灰
    "K": (42, 38, 56, 255),     # 墨色底
    # 青 / 冰 / 水
    "C": (110, 224, 240, 255),  # 亮青
    "c": (58, 152, 188, 255),   # 深青
    "I": (196, 240, 255, 255),  # 冰白
    "B": (76, 138, 232, 255),   # 湛蓝
    "b": (42, 74, 152, 255),    # 靛蓝
    # 金 / 黄 / 雷
    "Y": (255, 244, 152, 255),  # 雷光浅黄
    "G": (242, 194, 72, 255),   # 赤金
    "g": (176, 122, 42, 255),   # 古铜暗金
    "E": (132, 90, 52, 255),    # 岩土棕
    "e": (188, 140, 78, 255),   # 砂土亮棕
    # 火 / 赤 / 血
    "O": (252, 142, 52, 255),   # 炽橙
    "R": (222, 62, 54, 255),    # 朱红
    "r": (138, 28, 38, 255),    # 暗血红
    "P": (244, 144, 168, 255),  # 浅粉光
    # 玉 / 木 / 翠
    "J": (132, 234, 186, 255),  # 太清玉绿
    "T": (72, 182, 126, 255),   # 翠绿
    "t": (38, 112, 82, 255),    # 墨绿
    # 紫 / 空间
    "V": (188, 124, 238, 255),  # 亮紫
    "v": (110, 62, 168, 255),   # 暗紫
}

# 每个图标为精确 12×12 像素点阵，居中绘制在 16×16 画布的 (2..13, 2..13) 区域。
# finish() 在外围落 1px 描边 (1..14, 1..14)，四周严格保留 1px 透明安全边距。
ICON_GRIDS: dict[str, list[str]] = {
    # 1. 冰锥术 — 三枚斜刺尖锐冰锥，主锥居中凌厉，两侧辅锥呼应
    "bing_zhui_shu": [
        "........II..",
        ".......IWI..",
        "......ICWI..",
        "..II.ICCI...",
        "..IWIcCI.II.",
        ".ICCCcI.ICWI",
        ".IccCI.ICCI.",
        "...cI.IcCI..",
        "..cB.IcCI...",
        ".BB..cBI....",
        "....cB......",
        "...BB.......",
    ],
    # 2. 道法自然 — 阴阳太极轮盘外绕青金流气（对称 S 曲线）
    "dao_fa_zi_ran": [
        "...JJGGJJ...",
        "..JWWWWWWG..",
        ".JWWIWWKKWG.",
        "JWWWIWWKKKWG",
        "JWWWWWKKKKWG",
        "JWWWWKKKKKWG",
        "cWWWKKKKKKWg",
        "cWKKKKKKKWWg",
        "cBKKKWWKKKWg",
        ".cBKKWWKKWg.",
        "..cBBBBBBg..",
        "...cccccc...",
    ],
    # 3. 风雷双翼 — 舒展飞羽双翼：左青风翼、右金雷翼向两侧张开
    "feng_lei_yi": [
        "CC........YY",
        "CWCC....YYGY",
        "CCWCC..YYGGY",
        "cCCWW..GGGYg",
        ".cCWWGGGGGg.",
        ".cCWWGGGYg..",
        "..cCWWGGg...",
        "...cCGGg....",
        "....cGg.....",
        ".....G......",
        "............",
        "............",
    ],
    # 4. 火弹术 — 圆形炽焰火球向左上拖曳三缕火尾
    "huo_dan_shu": [
        "R.O.........",
        ".RO.R..OO...",
        "..O..OOYYOO.",
        "R..OOYYYYYYO",
        ".ROOYYWWWWYO",
        "..OYYWWWWYYO",
        ".ROOYYWWYYRO",
        "...OYYYYYRRO",
        "....OOYYORR.",
        ".....rORRR..",
        "......rrr...",
        "............",
    ],
    # 5. 剑心通明 — 晶莹心印被利剑贯心透芒
    "jian_xin": [
        "..........WW",
        "..JJJ.JJ.SW.",
        ".JWWJJWWJS..",
        "JWWWWWWWSC..",
        "JWWJCCWSJ...",
        "JWWCSCWJJ...",
        ".JWSCWJJ....",
        "..JCCJJ.....",
        ".gGgJJ......",
        ".GG.J.......",
        "gg..........",
        "............",
    ],
    # 6. 金刚不坏 — 厚重鎏金金刚古钟护身铭文
    "jin_gang_bu_huai": [
        "....GGGG....",
        "...GYYYYG...",
        "...gGGGGg...",
        "..GYYWWYYG..",
        "..GYYGGYYG..",
        ".GGGYGGYGGG.",
        ".GGgGGGGgGG.",
        ".GGgGYYGgGG.",
        "GGgGGGGGgGGG",
        "GGYYYYYYYYGG",
        "gGGGGGGGGGGg",
        ".gggggggggg.",
    ],
    # 7. 雷咒术 — 锐利锯齿闪电符印炸裂电弧
    "lei_zhou_shu": [
        ".....YYY....",
        "....YWWY..Y.",
        "...YWWY..Y..",
        "..YWWY..B...",
        ".YWWYYYYB...",
        ".YWYYYYYY...",
        "..BBBBYWYY..",
        "...B.YWWY...",
        "....YWWY.Y..",
        "...YWWY.....",
        "...YYB......",
        "..YB........",
    ],
    # 8. 灵台清明 — 明净玉镜映照星芒，坐落青莲宝座
    "ling_tai": [
        "....CCCC....",
        "...CIWWIC...",
        "..CIWWWWIC..",
        "..CWWYYWWC..",
        "..CWWYYWWC..",
        "..CIWWWWIC..",
        "...CIWWIC...",
        "....CCCC....",
        ".TT.JGGJ.TT.",
        "TTTJJTTJJTTT",
        ".tTTJJJJTTt.",
        "..tttttttt..",
    ],
    # 9. 破空斩 — 凌厉宽阔青白弧形剑气裂空
    "po_kong_zhan": [
        "........CCWW",
        "......CCWWII",
        "....CCWWIIWW",
        "...CCWWIIWCC",
        "..CWWIIWCC..",
        ".CWWIWWCc...",
        ".CWWWCc.....",
        "CWWWCc......",
        "CWWCc.......",
        "cWCc........",
        "cc..........",
        "............",
    ],
    # 10. 菩提心法 — 经典心形菩提叶尖朝上，金脉贯心蕴禅光
    "pu_ti_xin_fa": [
        ".....YY.....",
        "....JJJJ....",
        "...JTTTTJ...",
        "..JTTGGTTJ..",
        ".JTTTYYTTTJ.",
        "JTTTJYYJTTTJ",
        "JTTJJWWJJTTJ",
        ".TTJJYYJJTT.",
        ".tTTJYYJTTt.",
        "..ttTYYTtt..",
        "...tTGGTt...",
        ".....gg.....",
    ],
    # 11. 三昧真火 — 三道鲜明分叉赤金神火舌（左赤中金右橙）
    "san_mei_zhen_huo": [
        ".....WW.....",
        ".....YY.....",
        ".R..OYYO..O.",
        "RR..OYYO..OO",
        "RO..OYWO.OYO",
        "ROO.OYYO.OYO",
        "ROO.OYYO.OYO",
        "ROOOYYYYOORO",
        "rROYYYYYYORr",
        ".rROOYYOORr.",
        "..rrOOOOrr..",
        "...rrrrrr...",
    ],
    # 12. 身外化身 — 双影金身化身并立，中隔深金影边清晰分体
    "shen_wai_hua_shen": [
        "..YY....GG..",
        ".YWWY..GYYG.",
        ".YWWY..GYYG.",
        "..gGg..gGGg.",
        ".YWWY..GYYG.",
        "YWWWWY.GGGGG",
        "YWWYWW.GggGG",
        ".YWWY..GggG.",
        ".YWWY..gGGg.",
        ".YY.YY.GG.GG",
        ".g..g..g..g.",
        "............",
    ],
    # 13. 神行百变 — 经典飞羽灵靴：白金翼展自靴跟扬起
    "shen_xing": [
        "......WW....",
        "CC...SWWC...",
        ".CC..SWWCC..",
        "..WWSSWWCC..",
        "..WWWWSS....",
        "...WWSSWW...",
        "...BWWWWW...",
        "..cBWWWWWW..",
        ".cCBWWWWWWB.",
        "cCBBWWWWWWB.",
        "...gGGGGGGg.",
        "............",
    ],
    # 14. 升龙击 — 昂首青金真龙侧影（双角/赤瞳/张口冲霄）
    "sheng_long_ji": [
        "..GG....GG..",
        "...GG..GGY..",
        "....GYYYYY..",
        "...GYYRYYYW.",
        "..GYYYYYYYYW",
        "..GGYYggg...",
        ".gGGYYWWYY..",
        ".gJJGYYYYg..",
        "..JJTTGGg...",
        "..cJJTTg....",
        "...cJTTg....",
        "....ccg.....",
    ],
    # 15. 缩地成寸 — 紫霄星旋空间裂隙（斜十字传送芒+外环星点）
    "suo_di_cheng_cun": [
        "...VV..VV...",
        "..VVV..VVV..",
        ".VV..WW..VV.",
        "VV..VWWV..VV",
        "...VWCCWV...",
        "..WWCIICWW..",
        "..WWCIICWW..",
        "...VWCCWV...",
        "vv..VWWV..vv",
        ".vv..WW..vv.",
        "..vvv..vvv..",
        "...vv..vv...",
    ],
    # 16. 太清神光 — 青白玉芒菱镜迸发神光射线
    "tai_qing_shen_guang": [
        ".....WW.....",
        ".C...II...C.",
        "..C..JJ..C..",
        "...CJJJJC...",
        "..JJWWWWJJ..",
        "WIJJWWWWJJIW",
        "WIJJWWWWJJIW",
        "..JJWWWWJJ..",
        "...CJJJJC...",
        "..C..JJ..C..",
        ".C...II...C.",
        ".....WW.....",
    ],
    # 17. 天雷引 — 乌云压顶引落粗壮金白神雷
    "tian_lei_yin": [
        "..DDDDDDDD..",
        ".DDMMSSMMDD.",
        "DDMMMMMMMMDD",
        ".DDYYYYYYDD.",
        "..DDYWWYDD..",
        "...YWWY.....",
        "..YWWYYY....",
        "...YYWWY....",
        "....YWWY....",
        "...YWWY.....",
        "...YWY......",
        "....Y.......",
    ],
    # 18. 铁布衫 — 宽肩铆钉玄铁重甲胸铠，中缝护心金带
    "tie_bu_shan": [
        "MM..gggg..MM",
        "MSSSSDDSSSSM",
        "MSSMSGGSMSSM",
        "MMSSSDDSSSMM",
        "..MSSSSSSM..",
        "..MSDDDDMS..",
        "..MSSSSSSM..",
        "..MSDDDDMS..",
        "..MMSSSSMM..",
        "..gGGGGGGg..",
        "..DDMMMMDD..",
        "...DDDDDD...",
    ],
    # 19. 土盾术 — 棱角分明八角金边岩土盾牌，十字岩纹浮雕
    "tu_dun_shu": [
        "..GGGGGGGG..",
        ".GeeeeeeeeG.",
        "GeEEeGGeeEeG",
        "GeEEeGGeEEeG",
        "GeEegYYgeEEg",
        "GeEEGGGGEEeg",
        ".gEeEGGeeEg.",
        ".gEeEGGeeEg.",
        "..gEEggeeG..",
        "...gEEEEg...",
        "....gEEg....",
        ".....gg.....",
    ],
    # 20. 突进斩 — 水平疾刺长剑拖曳锐利破风线
    "tu_jin_zhan": [
        "............",
        "..CC........",
        "....CC..S...",
        ".CCCCC.SWW..",
        "CCWWWWGSWWWC",
        "WWGGGGWWWWWW",
        "CCWWWWGSWWWC",
        ".CCCCC.SWW..",
        "....CC..S...",
        "..CC........",
        "............",
        "............",
    ],
    # 21. 万剑归宗 — 五柄金白飞剑扇形齐聚冲天
    "wan_jian_gui_zong": [
        ".....WW.....",
        ".WW..WW..WW.",
        ".SW.SWWS.WS.",
        "..S.SWWS.S..",
        "..SW.WW.WS..",
        "W..S.GG.S..W",
        "SW.G.GG.G.WS",
        ".SG.GGGG.GS.",
        "..gGGGGGGg..",
        "...gGGGGg...",
        "....GGGG....",
        ".....gg.....",
    ],
    # 22. 旋风斩 — 螺旋飓风三层横向风刃漩涡（上宽下收）
    "xuan_feng_zhan": [
        "..CCCCCCCC..",
        ".CWWWWWWWWC.",
        "CWWIccccIWWC",
        ".ccCCCCWWcc.",
        "..CWWWWWWI..",
        "..cCcccWWc..",
        "...CCCWWc...",
        "...cWWWCc...",
        "....cCCc....",
        "....cWWc....",
        ".....cc.....",
        "............",
    ],
    # 23. 玄龟护体 — 碧玉六角龟甲玄纹穹盾（清晰放射六边甲缝）
    "xuan_gui_hu_ti": [
        "...JJJJJJ...",
        "..JTtTTtTJ..",
        ".JTTtTTtTTJ.",
        "JtttJJJJtttJ",
        "JTTJWWWWJTTJ",
        "JTTJWJJWJTTJ",
        "JTTJWJJWJTTJ",
        "JtttJJJJtttJ",
        ".tTTtTTtTTt.",
        "..tTtTTtTt..",
        "...tttttt...",
        "............",
    ],
    # 24. 血影斩 — 猩红弯月血刃弧光拖暗影裂纹
    "xue_ying_zhan": [
        ".........RRR",
        "......rRRPWW",
        "....rRRPWWPR",
        "...rRRPWWPR.",
        "..rRRPWWRr..",
        ".rRRPWWRr...",
        ".rRRPPRr..r.",
        ".rRRPRr..rr.",
        "..rRRr..r...",
        "..rrr.......",
        "...r........",
        "............",
    ],
    # 25. 御剑术 — 银青仙剑乘青白流风凌空飞驰
    "yu_jian_shu": [
        "..........WW",
        ".........SWW",
        "........SWWS",
        ".......SWWS.",
        "......SWWS..",
        ".....SWWS.C.",
        "..CCgGGS.CC.",
        ".CCCGGgCCC..",
        ".CC.gGC.C...",
        "CC..gC......",
        "...gC.......",
        "............",
    ],
}


def _check_grid_shape(skill_id: str, grid: list[str]) -> None:
    if len(grid) != 12:
        raise ValueError(f"{skill_id}: expected 12 rows, got {len(grid)}")
    for y, row in enumerate(grid):
        if len(row) != 12:
            raise ValueError(f"{skill_id} row {y}: expected 12 cols, got {len(row)}")
        for ch in row:
            if ch not in PALETTE:
                raise KeyError(f"{skill_id}: unknown palette key {ch!r}")


def draw_icon(skill_id: str) -> Canvas:
    grid = ICON_GRIDS[skill_id]
    _check_grid_shape(skill_id, grid)
    c = Canvas(FRAME, FRAME)
    ox, oy = 2, 2
    for y, row in enumerate(grid):
        for x, ch in enumerate(row):
            col = PALETTE[ch]
            if col[3] > 0:
                c.px(ox + x, oy + y, col)
    return c


def render(skill_id: str):
    c = draw_icon(skill_id)
    for _ in range(3):
        c.seal_holes(2)
        solid = c.a[..., 3] > 0
        thin = thin_cavities(solid | outline_ring(solid), 2)
        if not thin:
            break
        for comp in thin:
            fill_region(c, comp)
    return finish(c, OUTLINE, light=1.06, dark=0.88, bottom=0.92)


def skill_ids() -> list[str]:
    with open(os.path.join(ROOT, "data", "skills.json"), encoding="utf-8") as f:
        return sorted(row["id"] for row in json.load(f))


def iter_assets() -> list[dict]:
    ids = skill_ids()
    return [{
        "group": "skills",
        "frame": (FRAME, FRAME),
        "anchor": (8, 15),
        "air_ok": set(ids),
        "states": {sid: [render(sid)] for sid in ids},
    }]


def main():
    ids = skill_ids()
    missing = [sid for sid in ids if sid not in ICON_GRIDS]
    if missing:
        raise KeyError(f"未覆盖的技能图标: {missing}")
    images = [render(sid) for sid in ids]
    os.makedirs(OUT_DIR, exist_ok=True)
    entries = {}
    for i, (sid, img) in enumerate(zip(ids, images)):
        save_png(img, os.path.join(OUT_DIR, f"skill_{sid}.png"))
        entries[sid] = {"col": i % COLS, "row": i // COLS}
    atlas = sheet(images, FRAME, FRAME, COLS)
    save_png(atlas, os.path.join(OUT_DIR, "skill_sheet.png"))
    manifest = {
        "generator": "tools/pixelart/skill_icon_sprites.py",
        "frame_size": FRAME,
        "sheet": "skill_sheet.png",
        "sheet_cols": COLS,
        "sheet_rows": (len(ids) + COLS - 1) // COLS,
        "skills": entries,
    }
    with open(os.path.join(OUT_DIR, "manifest.json"), "w", encoding="utf-8") as f:
        json.dump(manifest, f, ensure_ascii=False, indent=2, sort_keys=True)
        f.write("\n")
    os.makedirs(PREVIEW_DIR, exist_ok=True)
    save_png(preview(atlas, scale=8, fw=FRAME, fh=FRAME), os.path.join(PREVIEW_DIR, "skill_preview.png"))
    print(f"[pixelart] {len(ids)} 技能图标 → {os.path.relpath(OUT_DIR, ROOT)}")


if __name__ == "__main__":
    main()
