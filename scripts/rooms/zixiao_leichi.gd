# 紫霄雷池（天界·凌霄殿外九天神雷金仙秘境，Portal 房间模式，realm 11）
# 入口雷廊（紫电仙卫）→ 雷霆重压禁飞带（NoFly_ThunderPool）+ 两座紫霄雷池（雷元素伤害，上方导雷玉阶跨跃）
# → 中央镇雷台（雷灵战偶×2 + 紫霄祭坛精英·狂暴雷灵战偶，上方高台隐匿极品灵石×2）
# → 东侧雷尊殿（紫电仙卫 + 九天雷尊 Boss x=432，命名掉落表 zixiao_leichi 必掉天品武器紫霄神雷剑 + 极品灵石×2）。
extends Node2D

const WC = preload("res://scripts/world_common.gd")
const NO_FLY = preload("res://scripts/zones/no_fly_zone.gd")


class ThunderPoolZone extends Area2D:
	## 紫霄雷池电浆区：每 tick 造成 DMG_ELEMENTAL(2) + ELEM_LEI(6) 雷元素伤害（雷纹佩/紫霄神雷剑雷抗可减免）。
	var damage_frac := 0.06
	var tick := 0.5
	var _dot := 0.0

	func _ready():
		set_collision_layer_value(1, false)
		set_collision_mask_value(3, true)
		set_deferred("monitoring", true)
		add_to_group("thunder_pools")
		load("res://scripts/art/environment_visual.gd").call("attach", self, "thunder_strike")
		set_physics_process(true)

	func _physics_process(delta: float):
		var bodies = get_overlapping_bodies()
		if bodies.is_empty():
			_dot = 0.0
			return
		_dot += delta
		while _dot >= tick:
			_dot -= tick
			for b in bodies:
				if b.name == "Player":
					b.call("take_damage_typed", float(b.call("get_max_health")) * damage_frac, 2, 6, self)
					break


func _make_thunder_pool(x: float, y: float, w: float, h: float, pname: String, frac := 0.06) -> Area2D:
	var tp := ThunderPoolZone.new()
	tp.name = pname
	tp.position = Vector2(x, y)
	tp.damage_frac = frac
	var shape := CollisionShape2D.new()
	var rect := RectangleShape2D.new()
	rect.size = Vector2(w, h)
	shape.shape = rect
	tp.add_child(shape)
	# 首层 Polygon2D 供 environment_visual.gd 挂载动态雷弧帧
	var arc_vis := Polygon2D.new()
	arc_vis.color = Color(0.68, 0.92, 1.0, 0.88)
	arc_vis.polygon = PackedVector2Array([Vector2(-w / 2, -h / 2), Vector2(w / 2, -h / 2), Vector2(w / 2, h / 2), Vector2(-w / 2, h / 2)])
	tp.add_child(arc_vis)
	# 底层紫金雷浆液面辉光
	var base_vis := Polygon2D.new()
	base_vis.z_index = -2
	base_vis.color = Color(0.46, 0.24, 0.88, 0.82)
	base_vis.polygon = PackedVector2Array([Vector2(-w / 2, -h / 2 + 4), Vector2(w / 2, -h / 2 + 4), Vector2(w / 2, h / 2), Vector2(-w / 2, h / 2)])
	tp.add_child(base_vis)
	add_child(tp)
	return tp


func _ready():
	WC.make_landmark(self, 196, 30, "紫霄雷池", Color(0.86, 0.72, 1.0, 1))

	# 雷霆重压区（西侧雷池空域禁飞，须借导雷玉阶跃池而过）
	var nf = NO_FLY.new()
	nf.name = "NoFly_ThunderPool"
	nf.position = Vector2(140, 180)
	var nfshp := CollisionShape2D.new()
	var nfrect := RectangleShape2D.new()
	nfrect.size = Vector2(96, 132)
	nfshp.shape = nfrect
	nf.add_child(nfshp)
	var nfvis := Polygon2D.new()
	nfvis.color = Color(0.48, 0.3, 0.9, 0.32)
	nfvis.polygon = PackedVector2Array([Vector2(-48, -66), Vector2(48, -66), Vector2(48, 66), Vector2(-48, 66)])
	nf.add_child(nfvis)
	add_child(nf)

	# 紫霄雷池×2（雷浆池底 + 上方悬空导雷玉阶跨跃）
	_make_thunder_pool(140, 240, 64, 24, "ThunderPool0")
	_make_thunder_pool(340, 240, 64, 24, "ThunderPool1")

	# 紫电仙卫×2（远程雷元素弹 proj_element="lei"，realm 11）
	WC.spawn_enemy_by_id(self, Vector2(82, 206), "zi_dian_xian_wei", "ZiDianXianWei0")
	WC.spawn_enemy_by_id(self, Vector2(392, 206), "zi_dian_xian_wei", "ZiDianXianWei1")

	# 雷灵战偶×2（重甲近战 flags=["heavy"]，realm 11）
	WC.spawn_enemy_by_id(self, Vector2(198, 206), "lei_ling_zhan_ou", "LeiLingZhanOu0")
	WC.spawn_enemy_by_id(self, Vector2(282, 206), "lei_ling_zhan_ou", "LeiLingZhanOu1")

	# 精英雷灵战偶（狂暴词缀 kuang_bao，镇守中央紫霄祭坛）
	WC.spawn_enemy_by_id(self, Vector2(240, 124), "lei_ling_zhan_ou", "LeiLingZhanOuElite", 1, "kuang_bao")

	# 九天雷尊 Boss（realm 11；命名掉落表 zixiao_leichi 必掉紫霄神雷剑 + 极品灵石×2）
	var boss = WC.spawn_enemy_by_id(self, Vector2(432, 200), "jiu_tian_lei_zun", "Boss_JiuTianLeiZun")
	if boss:
		var poly = boss.get_node_or_null("Polygon2D")
		if poly:
			poly.scale = Vector2(1.5, 1.5)
		boss.connect("boss_died", Callable(WC, "on_boss_died"))
		boss.connect("boss_died", Callable(self, "_on_boss_died"))

	# 隐藏秘藏（剑冢雷髓高台）：极品灵石×2
	WC.spawn_item_pickup(self, Vector2(240, 82), "spirit_stone_peak", 2)

	# 秘境压制修为：紫霄雷池压到金仙 realm 11
	call_deferred("_suppress_player", 11)
	call_deferred("_link_exit_portal")

	print("紫霄雷池")


func _suppress_player(realm: int):
	var p = get_tree().current_scene.find_child("Player", true, false)
	if p:
		p.set("suppressed_realm", realm)
		if realm < 0:
			p.call("set_flight_blocked", false)


# 出口 Portal 由 C++ Portal::_enter 在本脚本 _ready 之后创建，deferred 再连接
func _link_exit_portal():
	var ep = get_node_or_null("ExitPortal")
	if ep and not ep.is_connected("body_entered", Callable(self, "_on_player_exit")):
		ep.connect("body_entered", Callable(self, "_on_player_exit"))


func _on_player_exit(_body: Node):
	_suppress_player(-1)


# 雷尊殿秘藏双保险：命名掉落表 zixiao_leichi 之外再补发一份天品武器紫霄神雷剑与极品灵石×2
func _on_boss_died():
	WC.spawn_item_pickup(self, Vector2(418, 214), "zi_xiao_shen_lei_jian", 1)
	WC.spawn_item_pickup(self, Vector2(438, 214), "spirit_stone_peak", 2)
