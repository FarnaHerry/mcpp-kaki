# 幽冥血海（第 6 大洲，大乘门槛 realm 8；经地府黄泉路西端血海门沉入）
# 血海彼岸·骸骨浅滩（骨桥跃血池 + 血煞鬼/血鸦蝠/修罗战将）→
# 鬼市驿站（安全区：鬼市牙人 + 孟婆茶摊）→
# 修罗战墟·血殿前庭（血煞禁飞弱水 + 隐藏高台秘藏极品灵石）→ 阿修罗血殿 Portal 秘境
extends Node2D

const WC = preload("res://scripts/world_common.gd")
const FIRE_ZONE = preload("res://scripts/zones/fire_zone.gd")
const NO_FLY_ZONE = preload("res://scripts/zones/no_fly_zone.gd")

var _difu_inside := false

func _ready():
	call_deferred("_setup")

func _input(event):
	WC.handle_input(self, event)

func _process(_delta):
	if _difu_inside and Input.is_action_just_pressed("up"):
		var gm = get_node_or_null("GameManager")
		if gm:
			_difu_inside = false
			gm.call("enter_difu")

# 血雾/黑曜石远景（装饰，不改背景贴图与碰撞）
func _make_blood_haze(x0: float, x1: float):
	var haze = Polygon2D.new()
	haze.color = Color(0.24, 0.03, 0.05, 0.45)
	haze.polygon = PackedVector2Array([Vector2(x0, -20), Vector2(x1, -20), Vector2(x1, 270), Vector2(x0, 270)])
	haze.z_index = -20
	add_child(haze)
	# 远处血浪带
	var wave = Polygon2D.new()
	wave.color = Color(0.45, 0.05, 0.08, 0.55)
	wave.polygon = PackedVector2Array([Vector2(x0, 212), Vector2(x1, 206), Vector2(x1, 270), Vector2(x0, 270)])
	wave.z_index = -8
	add_child(wave)

# 黑曜石巨柱/骨碑（装饰）
func _make_obsidian_spire(x: float, y_base: float, h: float, w := 24.0):
	var spire = Polygon2D.new()
	spire.color = Color(0.08, 0.04, 0.07, 0.95)
	spire.polygon = PackedVector2Array([
		Vector2(-w * 0.5, 0),
		Vector2(w * 0.5, 0),
		Vector2(w * 0.25, -h * 0.72),
		Vector2(0, -h),
		Vector2(-w * 0.3, -h * 0.65),
	])
	spire.position = Vector2(x, y_base)
	spire.z_index = -5
	add_child(spire)

# 骸骨桥墩装饰（搭配单向平台使用）
func _make_bone_rib(x: float, y_base: float):
	var rib = Polygon2D.new()
	rib.color = Color(0.82, 0.76, 0.68, 0.78)
	rib.polygon = PackedVector2Array([
		Vector2(-6, 0), Vector2(6, 0), Vector2(10, -26), Vector2(2, -38),
		Vector2(-4, -36), Vector2(-10, -20),
	])
	rib.position = Vector2(x, y_base)
	rib.z_index = -2
	add_child(rib)

# 血煞沸池（借 FireZone 实现持续灼血伤害）
func _make_blood_fire(x: float, y: float, w: float, h: float, frac := 0.06):
	var fz = FIRE_ZONE.new()
	fz.name = "BloodPool_%d" % int(x)
	fz.position = Vector2(x, y)
	fz.set("damage_frac", frac)
	var shape = CollisionShape2D.new()
	var rect = RectangleShape2D.new()
	rect.size = Vector2(w, h)
	shape.shape = rect
	fz.add_child(shape)
	var vis = Polygon2D.new()
	vis.color = Color(0.75, 0.06, 0.1, 0.85)
	vis.polygon = PackedVector2Array([Vector2(-w / 2, -h / 2), Vector2(w / 2, -h / 2), Vector2(w / 2, h / 2), Vector2(-w / 2, h / 2)])
	fz.add_child(vis)
	add_child(fz)
	return fz

# 弱血禁飞区（借 NoFlyZone 禁飞，赤黑血色）
func _make_weak_blood(x: float, y: float, w: float, h: float):
	var nz = NO_FLY_ZONE.new()
	nz.name = "WeakBlood_%d" % int(x)
	nz.position = Vector2(x, y)
	var shape = CollisionShape2D.new()
	var rect = RectangleShape2D.new()
	rect.size = Vector2(w, h)
	shape.shape = rect
	nz.add_child(shape)
	var vis = Polygon2D.new()
	vis.color = Color(0.45, 0.04, 0.08, 0.6)
	vis.polygon = PackedVector2Array([Vector2(-w / 2, -h / 2), Vector2(w / 2, -h / 2), Vector2(w / 2, h / 2), Vector2(-w / 2, h / 2)])
	nz.add_child(vis)
	add_child(nz)
	return nz

func _setup():
	var ctx = WC.setup(self)
	var player = ctx.player
	var camera = ctx.camera
	var hint = ctx.hint

	_make_blood_haze(-60, 2620)
	WC.make_landmark(self, 150, 58, "幽冥血海 · 骸骨浅滩", Color(1.0, 0.35, 0.35, 1))

	# 地：全程黑曜血岸（-50..2600）+ 左右绝壁
	WC.make_ground(self, -50, 2600, 238)
	WC.make_wall(self, -44, 40, 270, Color(0.22, 0.05, 0.08, 1))
	WC.make_wall(self, 2594, 40, 270, Color(0.22, 0.05, 0.08, 1))

	# 黑曜石巨柱 + 骸骨桥墩装饰
	for sx in [220, 460, 740, 1020, 1740, 1980, 2240, 2490]:
		_make_obsidian_spire(sx, 236, 70 + (sx % 3) * 28, 22)
	for bx in [390, 620, 860, 1890, 2110]:
		_make_bone_rib(bx, 236)

	# 返回地府黄泉路之门（出生点西侧）
	var ret_gate = Area2D.new()
	ret_gate.name = "ReturnDifuGate"
	ret_gate.position = Vector2(60, 210)
	ret_gate.set_collision_layer_value(1, false)
	ret_gate.set_collision_mask_value(3, true)
	var rgs = CollisionShape2D.new()
	var rgr = RectangleShape2D.new()
	rgr.size = Vector2(32, 76)
	rgs.shape = rgr
	ret_gate.add_child(rgs)
	var rgv = Polygon2D.new()
	rgv.color = Color(0.55, 0.38, 0.82, 0.9)
	rgv.polygon = PackedVector2Array([Vector2(-7, -20), Vector2(7, -20), Vector2(7, 20), Vector2(-7, 20)])
	ret_gate.add_child(rgv)
	ret_gate.connect("body_entered", Callable(self, "_on_return_entered"))
	ret_gate.connect("body_exited", Callable(self, "_on_return_exited"))
	add_child(ret_gate)
	WC.make_landmark(self, 28, 152, "黄泉路", Color(0.7, 0.58, 0.95, 1))

	# ===== 血海彼岸 · 骸骨浅滩（0~1160）=====
	WC.create_checkpoint(self, 180)
	# 骨桥平台（跃过血煞沸池）
	WC.make_platform(self, 390, 188, 92)
	WC.make_platform(self, 580, 156, 86)
	WC.make_platform(self, 760, 178, 90)
	WC.make_platform(self, 960, 148, 96)
	_make_blood_fire(430, 234, 96, 18)
	_make_blood_fire(790, 234, 88, 18)
	# 敌军（避开鬼市驿站外框 1180..1660）
	WC.spawn_enemy_by_id(self, Vector2(520, 208), "xue_sha_gui", "XueShaGui0")
	WC.spawn_enemy_by_id(self, Vector2(820, 208), "xue_sha_gui", "XueShaGui1")
	WC.spawn_enemy_by_id(self, Vector2(680, 118), "xue_ya_fu", "XueYaFu0")
	WC.spawn_enemy_by_id(self, Vector2(1040, 108), "xue_ya_fu", "XueYaFu1")
	WC.spawn_enemy_by_id(self, Vector2(980, 206), "xiu_luo_zhan_jiang", "XiuLuoZhanJiang0")
	WC.create_checkpoint(self, 1120)

	# ===== 鬼市驿站（安全区：x=1420, half_w=120 → 外框 1180..1660）=====
	WC.create_town(self, 1420, 120, "鬼市驿站", [
		{"name": "鬼市牙人", "color": Color(0.62, 0.25, 0.28), "dx": -65, "lines": [
			"血海无涯，入此间者皆须防煞气蚀体。",
			"东行便是修罗战墟，深处阿修罗血殿凶险万分。",
			"若能斩得血海修罗王，其怀中血煞珠定然不凡。",
		]},
		{"name": "孟婆茶摊", "color": Color(0.55, 0.35, 0.42), "dx": 65, "heal": true},
	], 238.0)
	WC.spawn_quest_npc(self, Vector2(1308, 210), "blood_sea_purge")

	# ===== 修罗战墟 · 血殿前庭（1700~2600）=====
	WC.make_landmark(self, 1740, 58, "修罗战墟 · 血殿前庭", Color(1.0, 0.3, 0.28, 1))
	WC.create_checkpoint(self, 1740)
	# 骨桥 + 弱血禁飞区 + 血池
	_make_blood_fire(1940, 234, 90, 18)
	_make_weak_blood(2090, 186, 120, 108)
	WC.make_platform(self, 1880, 182, 84)
	WC.make_platform(self, 2010, 144, 84)
	WC.make_platform(self, 2160, 174, 88)
	# 隐藏高台秘藏（血海断骨之上：极品灵石×1）
	WC.make_platform(self, 2050, 74, 96, false)
	WC.spawn_item_pickup(self, Vector2(2050, 66), "spirit_stone_peak", 1)
	# 战墟守军
	WC.spawn_enemy_by_id(self, Vector2(1820, 208), "xue_sha_gui", "XueShaGui2")
	WC.spawn_enemy_by_id(self, Vector2(2120, 208), "xue_sha_gui", "XueShaGui3")
	WC.spawn_enemy_by_id(self, Vector2(1980, 110), "xue_ya_fu", "XueYaFu2")
	WC.spawn_enemy_by_id(self, Vector2(2260, 206), "xiu_luo_zhan_jiang", "XiuLuoZhanJiang1")

	# ===== 阿修罗血殿入口（Portal 房间模式，x=2440）=====
	WC.make_landmark(self, 2380, 108, "阿修罗血殿", Color(1.0, 0.42, 0.3, 1))
	WC.create_portal(self, 2440, "res://scenes/rooms/xiuluo_xuedian.tscn", "[↑] 进入阿修罗血殿", player, camera, hint)
	for c in get_children():
		if c.get_class() == "Portal" and abs(c.position.x - 2440.0) < 1.0:
			c.set("room_bounds", Rect2(0, 0, 480, 270))

	print("幽冥血海 · 骸骨浅滩/鬼市驿站/修罗战墟")

func _on_return_entered(body: Node):
	if body.name != "Player":
		return
	if body.global_position.distance_to(Vector2(60, 210)) > 48.0:
		return
	_difu_inside = true
	var bus = get_node_or_null("SignalBus")
	if bus:
		bus.emit_signal("interaction_prompt", "[↑] 重返黄泉路", true)

func _on_return_exited(body: Node):
	if body.name != "Player" or not _difu_inside:
		return
	_difu_inside = false
	var bus = get_node_or_null("SignalBus")
	if bus:
		bus.emit_signal("interaction_prompt", "", false)
