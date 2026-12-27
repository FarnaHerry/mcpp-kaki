# 蓬莱仙岛（第 7 大洲，化神门槛 realm 5；经东胜神洲东海之滨仙渡乘风而至）
# 碧海琼崖（翠玉海崖跳台 + 仙鹤妖/碧海鲛人/玄甲海卫 + 灵草）→
# 迎仙坊（安全区：商店掌柜 + 蓬莱散仙 + 海云茶肆 + 任务 NPC）→
# 云海仙阙·归墟海岬（浮空云屿隐藏上品灵石×2 + 千年灵芝）→ 归墟海眼 Portal 秘境
extends Node2D

const WC = preload("res://scripts/world_common.gd")
const DONGSHENG_SCENE = "res://scenes/main.tscn"
const DONGSHENG_RETURN_POS = Vector2(8240, 200)
const RETURN_GATE_POS = Vector2(60, 210)
const RETURN_PROMPT = "[↑] 乘风返东海"

var _return_inside := false

func _ready():
	call_deferred("_setup")

func _input(event):
	WC.handle_input(self, event)

func _process(_delta):
	if _return_inside and Input.is_action_just_pressed("up"):
		_return_to_dongsheng()

func _return_to_dongsheng():
	_return_inside = false
	var cm = get_node_or_null("ContinentManager")
	if cm and bool(cm.call("travel_to_direct_to", "dongsheng", DONGSHENG_RETURN_POS.x, DONGSHENG_RETURN_POS.y)):
		return
	var gm = get_node_or_null("GameManager")
	if gm:
		gm.call("request_scene_change", DONGSHENG_SCENE, DONGSHENG_RETURN_POS)

# 碧海仙雾与琼海波光（远景装饰，无碰撞）
func _make_sea_mist(x0: float, x1: float):
	var sky_tint = Polygon2D.new()
	sky_tint.color = Color(0.06, 0.24, 0.30, 0.38)
	sky_tint.polygon = PackedVector2Array([Vector2(x0, -20), Vector2(x1, -20), Vector2(x1, 270), Vector2(x0, 270)])
	sky_tint.z_index = -20
	add_child(sky_tint)
	var sea_band = Polygon2D.new()
	sea_band.color = Color(0.10, 0.48, 0.52, 0.48)
	sea_band.polygon = PackedVector2Array([Vector2(x0, 210), Vector2(x1, 204), Vector2(x1, 270), Vector2(x0, 270)])
	sea_band.z_index = -8
	add_child(sea_band)

# 仙岛祥云（半透明青白瑞云，无碰撞）
func _make_jade_cloud(x: float, y: float, w: float):
	var cloud = Polygon2D.new()
	cloud.color = Color(0.84, 0.98, 0.96, 0.42)
	var h = w * 0.22
	cloud.polygon = PackedVector2Array([
		Vector2(-w * 0.5, 0), Vector2(-w * 0.25, -h), Vector2(w * 0.25, -h),
		Vector2(w * 0.5, 0), Vector2(w * 0.25, h * 0.5), Vector2(-w * 0.25, h * 0.5),
	])
	cloud.position = Vector2(x, y)
	cloud.z_index = -6
	add_child(cloud)

# 翠玉奇峰/仙松石笋（装饰）
func _make_jade_spire(x: float, y_base: float, h: float, w := 22.0):
	var spire = Polygon2D.new()
	spire.color = Color(0.16, 0.44, 0.42, 0.9)
	spire.polygon = PackedVector2Array([
		Vector2(-w * 0.5, 0),
		Vector2(w * 0.5, 0),
		Vector2(w * 0.28, -h * 0.72),
		Vector2(0, -h),
		Vector2(-w * 0.32, -h * 0.66),
	])
	spire.position = Vector2(x, y_base)
	spire.z_index = -5
	add_child(spire)

# JSON 合并前的敌情兜底（data/enemies.json 已含条目时 display_name 非空，本函数零操作）
func _spawn_penglai_enemy(pos: Vector2, enemy_id: String, ename: String) -> Node:
	var e = WC.spawn_enemy_by_id(self, pos, enemy_id, ename)
	if e == null or not String(e.get("display_name")).is_empty():
		return e
	var scale := 1.0 + 0.5 * 5.0 # realm 5 -> ×3.5
	e.set("realm", 5)
	match enemy_id:
		"xian_he_yao":
			e.set("display_name", "仙鹤妖")
			e.set("max_health", 135.0 * scale)
			e.set("current_health", 135.0 * scale)
			e.set("attack_damage", 32.0 * scale)
			e.set("move_speed", 110.0)
			e.set("detection_radius", 330.0)
			e.set("is_flying", true)
		"bi_hai_jiao_ren":
			e.set("display_name", "碧海鲛人")
			e.set("max_health", 145.0 * scale)
			e.set("current_health", 145.0 * scale)
			e.set("attack_damage", 34.0 * scale)
			e.set("move_speed", 80.0)
			e.set("detection_radius", 340.0)
			e.set("attack_range", 260.0)
			e.set("preferred_distance", 170.0)
			e.set("attack_cooldown", 1.2)
			e.set("is_ranged", true)
			e.set("proj_element", "shui")
		"xuan_jia_hai_wei":
			e.set("display_name", "玄甲海卫")
			e.set("max_health", 180.0 * scale)
			e.set("current_health", 180.0 * scale)
			e.set("attack_damage", 38.0 * scale)
			e.set("move_speed", 55.0)
			e.set("detection_radius", 260.0)
	return e

func _setup():
	var ctx = WC.setup(self)
	var player = ctx.player
	var camera = ctx.camera
	var hint = ctx.hint

	if not ctx.game_mgr.call("has_pending_bridge"):
		player.position = Vector2(150, 200)
		var scene_path = str(get_tree().current_scene.scene_file_path)
		ctx.game_mgr.call("set_checkpoint", Vector2(150, 200), scene_path)

	_make_sea_mist(-60, 2620)
	WC.make_landmark(self, 150, 58, "蓬莱仙岛 · 碧海琼崖", Color(0.55, 0.96, 0.88, 1))

	# 地：全程碧玉仙岸（-50..2600）+ 左右琼崖绝壁
	WC.make_ground(self, -50, 2600, 238)
	WC.make_wall(self, -44, 40, 270, Color(0.20, 0.44, 0.46, 1))
	WC.make_wall(self, 2594, 40, 270, Color(0.20, 0.44, 0.46, 1))

	# 翠玉奇峰与瑞云点缀
	for sx in [240, 500, 780, 1040, 1740, 1960, 2220, 2480]:
		_make_jade_spire(sx, 236, 68 + (sx % 3) * 26, 22.0)
	for cx in [360, 720, 1060, 1820, 2140]:
		_make_jade_cloud(cx, 92 + (cx % 3) * 20, 120.0)

	# 返回东胜神洲·东海之滨仙渡（出生点西侧 x=60）
	var ret_gate = Area2D.new()
	ret_gate.name = "ReturnDongshengGate"
	ret_gate.position = RETURN_GATE_POS
	ret_gate.set_collision_layer_value(1, false)
	ret_gate.set_collision_mask_value(3, true)
	var rgs = CollisionShape2D.new()
	var rgr = RectangleShape2D.new()
	rgr.size = Vector2(32, 76)
	rgs.shape = rgr
	ret_gate.add_child(rgs)
	var rgv = Polygon2D.new()
	rgv.color = Color(0.38, 0.88, 0.84, 0.9)
	rgv.polygon = PackedVector2Array([Vector2(-7, -20), Vector2(7, -20), Vector2(7, 20), Vector2(-7, 20)])
	ret_gate.add_child(rgv)
	ret_gate.connect("body_entered", Callable(self, "_on_return_entered"))
	ret_gate.connect("body_exited", Callable(self, "_on_return_exited"))
	add_child(ret_gate)
	WC.make_landmark(self, 24, 152, "东海之滨", Color(0.55, 0.90, 0.98, 1))

	# ===== 碧海琼崖（0~1120）：翠玉海崖跳台 + 灵草 + 蓬莱妖卫 =====
	WC.create_checkpoint(self, 180)
	WC.make_platform(self, 380, 184, 90)
	WC.make_platform(self, 560, 150, 88)
	WC.make_platform(self, 750, 176, 90)
	WC.make_platform(self, 940, 142, 96)
	WC.spawn_herb(self, Vector2(320, 214), "bing_xin_lian", 1)
	WC.spawn_herb(self, Vector2(560, 144), "bing_xin_lian", 1)
	WC.spawn_herb(self, Vector2(940, 136), "wu_dao_cha", 1)
	# 敌军（严格避开迎仙坊外框 1130..1630）
	_spawn_penglai_enemy(Vector2(480, 115), "xian_he_yao", "XianHeYao0")
	_spawn_penglai_enemy(Vector2(650, 208), "bi_hai_jiao_ren", "BiHaiJiaoRen0")
	_spawn_penglai_enemy(Vector2(860, 108), "xian_he_yao", "XianHeYao1")
	_spawn_penglai_enemy(Vector2(990, 206), "xuan_jia_hai_wei", "XuanJiaHaiWei0")
	WC.create_checkpoint(self, 1100)

	# ===== 迎仙坊（安全区：x=1380, half_w=130 → 安全区 1250..1510，外框 1130..1630）=====
	WC.create_town(self, 1380, 130, "迎仙坊", [
		{"name": "蓬莱散仙", "color": Color(0.35, 0.72, 0.70), "dx": -95, "lines": [
			"蓬莱孤悬东海之外，云雾锁岛，化神方见仙踪。",
			"岛东尽头乃是归墟海眼，万水归流、旋涡禁空。",
			"传闻归墟玄龟盘踞海眼深处，怀藏玄甲与蓬莱仙露。",
		]},
		{"name": "海云茶肆", "color": Color(0.42, 0.65, 0.56), "dx": 105, "heal": true},
	], 238.0)
	var keeper = ClassDB.instantiate("ShopKeeper")
	keeper.name = "ShopKeeper"
	keeper.position = Vector2(1430, 205)
	add_child(keeper)
	WC.spawn_quest_npc(self, Vector2(1335, 210), "penglai_immortal_dew")

	# ===== 云海仙阙 · 归墟海岬（1660~2600）=====
	WC.make_landmark(self, 1700, 58, "云海仙阙 · 归墟海岬", Color(0.52, 0.94, 0.92, 1))
	WC.create_checkpoint(self, 1700)
	WC.make_platform(self, 1820, 180, 86)
	WC.make_platform(self, 1980, 142, 88)
	WC.make_platform(self, 2160, 172, 90)
	WC.spawn_herb(self, Vector2(1980, 136), "wu_dao_cha", 1)
	# 浮空云屿高台：隐藏秘藏上品灵石×2 + 千年灵芝
	WC.make_platform(self, 2020, 72, 112, false)
	_make_jade_cloud(2020, 80, 128.0)
	WC.spawn_item_pickup(self, Vector2(2006, 64), "spirit_stone_high", 2)
	WC.spawn_herb(self, Vector2(2044, 66), "qian_nian_ling_zhi", 1)
	# 海岬守军
	_spawn_penglai_enemy(Vector2(1800, 208), "bi_hai_jiao_ren", "BiHaiJiaoRen1")
	_spawn_penglai_enemy(Vector2(1960, 106), "xian_he_yao", "XianHeYao2")
	_spawn_penglai_enemy(Vector2(2200, 206), "xuan_jia_hai_wei", "XuanJiaHaiWei1")

	# ===== 归墟海眼入口（Portal 房间模式，x=2420）=====
	WC.make_landmark(self, 2365, 108, "归墟海眼", Color(0.42, 0.95, 0.90, 1))
	WC.create_portal(self, 2420, "res://scenes/rooms/guixu_haiyan.tscn", "[↑] 进入归墟海眼", player, camera, hint)
	for c in get_children():
		if c.get_class() == "Portal" and abs(c.position.x - 2420.0) < 1.0:
			c.set("room_bounds", Rect2(0, 0, 480, 270))

	print("蓬莱仙岛 · 碧海琼崖/迎仙坊/归墟海岬")

func _on_return_entered(body: Node):
	if body.name != "Player":
		return
	if body.global_position.distance_to(RETURN_GATE_POS) > 48.0:
		return
	_return_inside = true
	var bus = get_node_or_null("SignalBus")
	if bus:
		bus.emit_signal("interaction_prompt", RETURN_PROMPT, true)

func _on_return_exited(body: Node):
	if body.name != "Player" or not _return_inside:
		return
	_return_inside = false
	if body.get_parent() != get_parent():
		return
	var bus = get_node_or_null("SignalBus")
	if bus:
		bus.emit_signal("interaction_prompt", "", false)
