# 归墟海眼（蓬莱仙岛·归墟海岬 海底旋涡秘境，Portal 房间模式，realm 5）
# 海眼旋涡水道（NoFlyZone 禁飞）→ 碧海鲛人×2（水弹远程）+ 珊瑚玉阶 →
# 玄甲海卫×2 + 精英·厚甲玄甲海卫守台 + 高礁隐藏千年珍珠 →
# 归墟玄龟 Boss（realm 5，命名表 guixu_haiyan 必掉归墟玄甲 gui_xu_xuan_jia + 蓬莱仙露 peng_lai_xian_lu）
extends Node2D

const WC = preload("res://scripts/world_common.gd")
const NO_FLY = preload("res://scripts/zones/no_fly_zone.gd")

# JSON 合并前的敌情兜底（data/enemies.json 已含条目时 display_name 非空，零附加操作）
func _spawn_guixu_enemy(pos: Vector2, enemy_id: String, ename: String, elite_tier := 0, affix := "") -> Node:
	var e = WC.spawn_enemy_by_id(self, pos, enemy_id, ename)
	if e == null:
		return null
	if String(e.get("display_name")).is_empty():
		var scale := 1.0 + 0.5 * 5.0 # realm 5 -> ×3.5
		e.set("realm", 5)
		match enemy_id:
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
			"gui_xu_xuan_gui":
				e.set("display_name", "归墟玄龟")
				e.set("max_health", 200.0 * scale)
				e.set("current_health", 200.0 * scale)
				e.set("attack_damage", 46.0 * scale)
				e.set("move_speed", 50.0)
				e.set("detection_radius", 430.0)
				e.set("attack_range", 42.0)
				e.set("attack_cooldown", 1.0)
				e.set("drop_table", "guixu_haiyan")
				e.set("is_boss", true) # 已入树，自动幂等 ×5 → 3500 HP
	if elite_tier > 0:
		e.call("make_elite", elite_tier, affix)
	return e

func _ready():
	WC.make_landmark(self, 168, 40, "归墟海眼", Color(0.45, 0.95, 0.88, 1))

	# ===== 海眼旋涡水道（x 40~124）：重水旋流禁飞，须踏珊瑚玉台过廊 =====
	var nf = NO_FLY.new()
	nf.name = "NoFly_SeaEyeVortex"
	nf.position = Vector2(82, 178)
	var nfshp = CollisionShape2D.new()
	var nfrect = RectangleShape2D.new()
	nfrect.size = Vector2(84, 110)
	nfshp.shape = nfrect
	nf.add_child(nfshp)
	var nfvis = Polygon2D.new()
	nfvis.color = Color(0.08, 0.42, 0.48, 0.52)
	nfvis.polygon = PackedVector2Array([Vector2(-42, -55), Vector2(42, -55), Vector2(42, 55), Vector2(-42, 55)])
	nf.add_child(nfvis)
	add_child(nf)

	# ===== 外涡廊道（x 80~230）：碧海鲛人×2 + 珊瑚/碧玉跳台 =====
	_spawn_guixu_enemy(Vector2(115, 205), "bi_hai_jiao_ren", "BiHaiJiaoRen0")
	_spawn_guixu_enemy(Vector2(185, 205), "bi_hai_jiao_ren", "BiHaiJiaoRen1")
	WC.make_platform(self, 140, 200, 52)
	WC.make_platform(self, 200, 170, 60)

	# ===== 海眼内庭（x 240~390）：玄甲海卫×2 + 精英·厚甲玄甲海卫守台 =====
	_spawn_guixu_enemy(Vector2(260, 208), "xuan_jia_hai_wei", "XuanJiaHaiWei0")
	_spawn_guixu_enemy(Vector2(335, 208), "xuan_jia_hai_wei", "XuanJiaHaiWei1")
	_spawn_guixu_enemy(Vector2(300, 146), "xuan_jia_hai_wei", "XuanJiaHaiWeiElite", 1, "hou_jia")
	var glow = Polygon2D.new()
	glow.color = Color(0.12, 0.55, 0.58, 0.22)
	glow.polygon = PackedVector2Array([Vector2(260, 100), Vector2(340, 100), Vector2(340, 145), Vector2(260, 145)])
	add_child(glow)

	# ===== 归墟渊坛（x 400~480）：归墟玄龟 Boss（realm 5，基础 200×3.5×5 = 3500 HP）=====
	var boss = _spawn_guixu_enemy(Vector2(432, 196), "gui_xu_xuan_gui", "Boss_GuiXuXuanGui")
	boss.get_node("Polygon2D").scale = Vector2(1.5, 1.5)
	boss.connect("boss_died", Callable(WC, "on_boss_died"))
	boss.connect("boss_died", Callable(self, "_on_boss_died"))
	# 玄玉渊座
	var altar = Polygon2D.new()
	altar.color = Color(0.08, 0.24, 0.28, 1)
	altar.polygon = PackedVector2Array([Vector2(416, 232), Vector2(448, 232), Vector2(448, 196), Vector2(432, 174), Vector2(416, 196)])
	add_child(altar)
	var trim = Polygon2D.new()
	trim.color = Color(0.38, 0.90, 0.82, 0.8)
	trim.polygon = PackedVector2Array([Vector2(421, 200), Vector2(432, 179), Vector2(443, 200), Vector2(432, 185)])
	add_child(trim)

	# ===== 隐藏秘藏（高处珊瑚玉台 JadePlat2）：千年珍珠 ×1 =====
	WC.spawn_item_pickup(self, Vector2(330, 100), "qian_nian_zhen_zhu", 1)

	# 秘境压制修为：归墟海眼压到 realm 5，出秘境还原 -1
	call_deferred("_suppress_player", 5)
	call_deferred("_link_exit_portal")

	print("归墟海眼")

func _exit_tree():
	if get_tree() != null and get_tree().current_scene != null:
		var p = get_tree().current_scene.find_child("Player", true, false)
		if p:
			p.set("suppressed_realm", -1)

func _suppress_player(realm: int):
	var p = get_tree().current_scene.find_child("Player", true, false)
	if p:
		p.set("suppressed_realm", realm)

func _link_exit_portal():
	var ep = get_node_or_null("ExitPortal")
	if ep and not ep.is_connected("body_entered", Callable(self, "_on_player_exit")):
		ep.connect("body_entered", Callable(self, "_on_player_exit"))

func _on_player_exit(_body: Node):
	_suppress_player(-1)

# 海眼秘藏双保险：命名表 guixu_haiyan 必掉归墟玄甲 + 蓬莱仙露；此回调兜底补发
func _on_boss_died():
	WC.spawn_item_pickup(self, Vector2(420, 218), "gui_xu_xuan_jia", 1)
	WC.spawn_item_pickup(self, Vector2(430, 218), "peng_lai_xian_lu", 1)
