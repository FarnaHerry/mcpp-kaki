# 盘丝古洞（西牛贺洲·灵台方寸山与流沙河之间，realm 4 幽绿暮紫蛛丝溶洞秘境）
# 外洞：蜘蛛精×2 巡游 + 毒蝎妖（蛛网低台伏击 + 内廊远程木毒弹）
# → 高层蛛网台：精英蜘蛛精（狂暴词缀）守护中品灵石×2 秘藏
# → 洞底丝巢：盘丝大仙 Boss（realm 4，命名掉落表 pan_si_dong 必掉碧毒珠 + 中品灵石）
extends Node2D

const WC = preload("res://scripts/world_common.gd")

func _ready():
	WC.make_landmark(self, 185, 36, "盘丝古洞", Color(0.62, 0.92, 0.72, 1))

	# ===== 外洞与洞廊：蜘蛛精×2（近战 realm4）+ 毒蝎妖×2（远程木系毒弹 realm4）=====
	WC.spawn_enemy_by_id(self, Vector2(120, 210), "zhi_zhu_jing", "ZhiZhuJing0")
	WC.spawn_enemy_by_id(self, Vector2(268, 210), "zhi_zhu_jing", "ZhiZhuJing1")
	WC.spawn_enemy_by_id(self, Vector2(185, 143), "du_xie_yao", "DuXieYao0")
	WC.spawn_enemy_by_id(self, Vector2(368, 210), "du_xie_yao", "DuXieYao1")

	# ===== 高层蛛网台：精英蜘蛛精（狂暴词缀 kuang_bao，守护隐藏秘藏）=====
	WC.spawn_enemy_by_id(self, Vector2(328, 102), "zhi_zhu_jing", "ZhiZhuJingElite", 1, "kuang_bao")

	# ===== 隐藏秘藏（高层蛛网台 WebPlat2）：中品灵石×2 =====
	WC.spawn_item_pickup(self, Vector2(292, 106), "spirit_stone_mid", 2)

	# ===== 洞底丝巢：盘丝大仙 Boss（realm 4，命名掉落表 pan_si_dong 必掉碧毒珠）=====
	var boss = WC.spawn_enemy_by_id(self, Vector2(432, 198), "pan_si_da_xian", "Boss_PanSiDaXian")
	if boss:
		boss.get_node("Polygon2D").scale = Vector2(1.45, 1.45)
		boss.connect("boss_died", Callable(WC, "on_boss_died"))
		boss.connect("boss_died", Callable(self, "_on_boss_died"))

	# 蛛巢底座装饰
	var nest = Polygon2D.new()
	nest.color = Color(0.28, 0.16, 0.34, 0.72)
	nest.polygon = PackedVector2Array([Vector2(404, 232), Vector2(462, 232), Vector2(456, 216), Vector2(432, 210), Vector2(410, 216)])
	add_child(nest)

	# 秘境压制修为：盘丝古洞压到 realm 4
	call_deferred("_suppress_player", 4)
	call_deferred("_link_exit_portal")

	print("盘丝古洞")

func _suppress_player(realm: int):
	var p = get_tree().current_scene.find_child("Player", true, false)
	if p:
		p.set("suppressed_realm", realm)

# 出口 Portal 由 C++ Portal::_enter 在本脚本 _ready 之后创建，deferred 再连接
func _link_exit_portal():
	var ep = get_node_or_null("ExitPortal")
	if ep and not ep.is_connected("body_entered", Callable(self, "_on_player_exit")):
		ep.connect("body_entered", Callable(self, "_on_player_exit"))

func _on_player_exit(_body: Node):
	_suppress_player(-1)

# 双保险补发碧毒珠（命名表 pan_si_dong 必掉一份挂在玩家父节点房间内，此为兜底）
func _on_boss_died():
	WC.spawn_item_pickup(self, Vector2(420, 218), "bi_du_zhu", 1)
