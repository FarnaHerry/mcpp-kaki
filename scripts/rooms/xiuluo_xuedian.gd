# 阿修罗血殿（幽冥血海·修罗战墟 秘境副本，Portal 房间模式）
# 弱血渡槽（NoFlyZone 禁飞）→ 血煞鬼×2 + 血鸦蝠×1 →
# 精英修罗战将（kuang_bao 守殿）→ 血海修罗王 Boss（realm 8，命名表 xiuluo_xuedian 必掉血煞珠 xue_sha_zhu + 极品灵石）
extends Node2D

const WC = preload("res://scripts/world_common.gd")
const NO_FLY = preload("res://scripts/zones/no_fly_zone.gd")

func _ready():
	WC.make_landmark(self, 168, 40, "阿修罗血殿", Color(1.0, 0.38, 0.32, 1))

	# ===== 弱血渡槽（x 40~120）：禁飞须踏台而行 =====
	var nf = NO_FLY.new()
	nf.name = "NoFly_WeakBlood"
	nf.position = Vector2(80, 178)
	var nfshp = CollisionShape2D.new()
	var nfrect = RectangleShape2D.new()
	nfrect.size = Vector2(80, 110)
	nfshp.shape = nfrect
	nf.add_child(nfshp)
	var nfvis = Polygon2D.new()
	nfvis.color = Color(0.45, 0.04, 0.08, 0.55)
	nfvis.polygon = PackedVector2Array([Vector2(-40, -55), Vector2(40, -55), Vector2(40, 55), Vector2(-40, 55)])
	nf.add_child(nfvis)
	add_child(nf)

	# ===== 前殿（x 80~230）：血煞鬼×2 + 血鸦蝠×1 + 过渡骨台 =====
	WC.spawn_enemy_by_id(self, Vector2(115, 205), "xue_sha_gui", "XueShaGui0")
	WC.spawn_enemy_by_id(self, Vector2(185, 205), "xue_sha_gui", "XueShaGui1")
	WC.spawn_enemy_by_id(self, Vector2(195, 128), "xue_ya_fu", "XueYaFu0")
	WC.make_platform(self, 140, 200, 50)
	WC.make_platform(self, 200, 170, 60)

	# ===== 殿心（x 250~390）：精英修罗战将（kuang_bao 守殿）=====
	WC.spawn_enemy_by_id(self, Vector2(300, 204), "xiu_luo_zhan_jiang", "XiuLuoZhanJiangElite", 1, "kuang_bao")
	var glow = Polygon2D.new()
	glow.color = Color(0.55, 0.08, 0.1, 0.22)
	glow.polygon = PackedVector2Array([Vector2(260, 100), Vector2(340, 100), Vector2(340, 145), Vector2(260, 145)])
	add_child(glow)

	# ===== 血座（x 400~480）：血海修罗王 Boss（realm 8，×5 血）=====
	var boss = WC.spawn_enemy_by_id(self, Vector2(432, 196), "xue_hai_xiu_luo_wang", "Boss_XueHaiXiuLuoWang")
	boss.get_node("Polygon2D").scale = Vector2(1.5, 1.5)
	boss.connect("boss_died", Callable(WC, "on_boss_died"))
	boss.connect("boss_died", Callable(self, "_on_boss_died"))
	# 血金王座
	var throne = Polygon2D.new()
	throne.color = Color(0.32, 0.05, 0.07, 1)
	throne.polygon = PackedVector2Array([Vector2(418, 232), Vector2(448, 232), Vector2(448, 196), Vector2(433, 172), Vector2(418, 196)])
	add_child(throne)
	var trim = Polygon2D.new()
	trim.color = Color(0.78, 0.56, 0.2, 0.8)
	trim.polygon = PackedVector2Array([Vector2(422, 200), Vector2(433, 177), Vector2(444, 200), Vector2(433, 184)])
	add_child(trim)

	# ===== 隐藏秘藏（殿心高台血金暗格）：极品灵石 ×1 =====
	WC.spawn_item_pickup(self, Vector2(330, 100), "spirit_stone_peak", 1)

	# 秘境压制修为：阿修罗血殿压到 realm 8
	call_deferred("_suppress_player", 8)
	call_deferred("_link_exit_portal")

	print("阿修罗血殿")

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

# 血殿秘藏双保险：命名表 xiuluo_xuedian 必掉血煞珠 + 极品灵石；此回调兜底补发
func _on_boss_died():
	WC.spawn_item_pickup(self, Vector2(420, 218), "xue_sha_zhu", 1)
	WC.spawn_item_pickup(self, Vector2(430, 218), "spirit_stone_peak", 1)
