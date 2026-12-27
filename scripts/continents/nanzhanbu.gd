# 南赡部洲（人间王朝，长安坊市；design/world-map.md v4）
# 长安：商店掌柜（灵石买卖）+ 五庄观人参果 + 地府入口（正式版）
extends Node2D

const WC = preload("res://scripts/world_common.gd")

func _ready():
	call_deferred("_setup")

func _input(event):
	WC.handle_input(self, event)

func _setup():
	var ctx = WC.setup(self)

	WC.make_landmark(self, 120, 140, "南赡部洲 · 长安郊外", Color(0.9, 0.8, 0.4, 1))

	WC.make_ground(self, -50, 2600, 238)
	WC.make_wall(self, -44, 40, 270)
	WC.make_wall(self, 2594, 40, 270)

	# 城郊：屋檐平台（跳跃）
	WC.make_platform(self, 450, 170, 100)
	WC.make_platform(self, 650, 130, 100)
	WC.make_platform(self, 900, 160, 100)
	WC.make_platform(self, 1300, 140, 110)

	WC.create_checkpoint(self, 100)
	WC.create_checkpoint(self, 1000)

	# 山贼（近战）+ 蛊雕（飞行）
	# 平衡（session 011）：炼虚区（realm6）原默认 HP1 一击秒，抬到 2~3 击量级 + 攻 30 成威胁
	for i in range(3):
		WC.spawn_enemy_by_id(self, Vector2(500 + i * 350, 210), "shan_zei", "ShanZei%d" % i)
	WC.spawn_enemy_by_id(self, Vector2(1300, 110), "gu_diao", "GuDiao")

	WC.spawn_herb(self, Vector2(300, 214), "zhi_xue_cao", 2)
	WC.spawn_herb(self, Vector2(1300, 134), "wu_dao_cha", 1)

	# ===== 长安坊市（商店系统，灵石买卖）=====
	WC.make_landmark(self, 1400, 120, "长安 · 坊市", Color(0.95, 0.85, 0.4, 1))
	var keeper = ClassDB.instantiate("ShopKeeper")
	keeper.name = "ShopKeeper"
	keeper.position = Vector2(1500, 205)
	add_child(keeper)
	# 长安坊市安全区（王城之内妖邪避走；掌柜/城隍与商店掌柜同城）
	WC.create_town(self, 1450, 130, "长安坊市", [
		{"name": "城隍", "color": Color(0.5, 0.42, 0.55), "dx": -90, "lines": [
			"长安城中，妖邪避走。",
			"大雁塔地宫藏佛门舍利。",
			"坊市交易，货比三家。",
		]},
		{"name": "悦来客栈", "color": Color(0.5, 0.48, 0.38), "dx": 55, "heal": true},
	], 238.0)
	WC.spawn_quest_npc(self, Vector2(1425, 210), "changan_demon_hunt")

	# ===== 大雁塔：地宫秘境入口（长安战斗秘境，守塔金刚 Boss + 舍利子秘藏）=====
	WC.make_landmark(self, 1615, 120, "大雁塔", Color(1.0, 0.85, 0.4, 1))
	WC.create_portal(self, 1650, "res://scenes/rooms/da_yan_ta.tscn", "[↑] 进入大雁塔地宫", ctx.player, ctx.camera, ctx.hint)

	# ===== 五庄观：人参果（镇观灵果）=====
	WC.make_landmark(self, 1800, 120, "五庄观（人参果）", Color(0.6, 0.9, 0.5, 1))
	WC.spawn_item_pickup(self, Vector2(1850, 232), "ren_shen_guo", 1)
	WC.spawn_item_pickup(self, Vector2(1900, 232), "spirit_stone", 20)

	# ===== 大雷音寺遗址：废寺秘境入口（五庄观以东荒野，心猿石像 Boss + 旃檀功德香秘藏）=====
	WC.make_landmark(self, 2380, 120, "大雷音寺遗址", Color(1.0, 0.85, 0.45, 1))
	WC.create_portal(self, 2450, "res://scenes/rooms/da_lei_yin_si.tscn", "[↑] 进入大雷音寺遗址", ctx.player, ctx.camera, ctx.hint)

	# ===== 地府入口（正式版：长安城内，design/world-map.md 南赡部洲地府入口）=====
	WC.make_landmark(self, 100, 60, "黄泉路入口（地府）", Color(0.6, 0.5, 0.9, 1))
	var difu_gate = load("res://scripts/gates/scene_gate.gd").new()
	difu_gate.name = "DifuGate"
	difu_gate.position = Vector2(240, 210)
	difu_gate.set("gm_method", "enter_difu")
	difu_gate.set("prompt", "[↑] 入黄泉路")
	var gs = CollisionShape2D.new()
	var gr = RectangleShape2D.new()
	gr.size = Vector2(32, 80)
	gs.shape = gr
	difu_gate.add_child(gs)
	var gv = Polygon2D.new()
	gv.color = Color(0.55, 0.4, 0.8, 1)
	gv.polygon = PackedVector2Array([Vector2(-7, -18), Vector2(7, -18), Vector2(7, 18), Vector2(-7, 18)])
	difu_gate.add_child(gv)
	add_child(difu_gate)

	print("南赡部洲 · 长安坊市")
