# 鲲鹏遗墟（北俱芦洲·高天云墟秘境，Portal 房间模式，realm 9）
# 背景：古鲲鹏展翼留下的高天残墟，苍青淡金风痕掠过断折浮柱。
# 罡风走廊（NoFlyZone 禁飞，踏浮云石台跃行）→ 风雷鸟×2（飞行）+ 鹏灵卫×2（远程风弹）
# + 精英鹏灵卫（迅捷词缀，镇守上层遗台）→ 鲲鹏残灵 Boss（x=432，命名掉落表 kun_peng_yi_xu 必掉鲲鹏羽 + 极品灵石）
extends Node2D

const WC = preload("res://scripts/world_common.gd")
const NO_FLY = preload("res://scripts/zones/no_fly_zone.gd")

func _ready():
	WC.make_landmark(self, 185, 34, "鲲鹏遗墟", Color(0.68, 0.94, 0.98, 1))

	# ===== 罡风走廊（入口风道，x 50~142）：禁飞须踏云石跃台 =====
	var nf = NO_FLY.new()
	nf.name = "NoFly_GustCorridor"
	nf.position = Vector2(96, 174)
	var nfshp = CollisionShape2D.new()
	var nfrect = RectangleShape2D.new()
	nfrect.size = Vector2(92, 118)
	nfshp.shape = nfrect
	nf.add_child(nfshp)
	var nfvis = Polygon2D.new()
	nfvis.color = Color(0.45, 0.85, 0.92, 0.34)
	nfvis.polygon = PackedVector2Array([Vector2(-46, -59), Vector2(46, -59), Vector2(46, 59), Vector2(-46, 59)])
	nf.add_child(nfvis)
	add_child(nf)

	# ===== 遗墟空域：风雷鸟×2（飞行 realm 9）=====
	WC.spawn_enemy_by_id(self, Vector2(185, 116), "feng_lei_niao", "FengLeiNiao0")
	WC.spawn_enemy_by_id(self, Vector2(352, 92), "feng_lei_niao", "FengLeiNiao1")

	# ===== 中庭石坪：鹏灵卫×2（远程风元素 realm 9）=====
	WC.spawn_enemy_by_id(self, Vector2(176, 208), "peng_ling_wei", "PengLingWei0")
	WC.spawn_enemy_by_id(self, Vector2(294, 208), "peng_ling_wei", "PengLingWei1")

	# ===== 上层遗台：精英鹏灵卫（迅捷词缀，守卫秘藏）=====
	WC.spawn_enemy_by_id(self, Vector2(316, 98), "peng_ling_wei", "PengLingWeiElite", 1, "xun_jie")

	# ===== 鲲鹏祭坛：鲲鹏残灵 Boss（realm 9，×5 血）=====
	var altar = Polygon2D.new()
	altar.color = Color(0.36, 0.46, 0.50, 1)
	altar.polygon = PackedVector2Array([Vector2(414, 232), Vector2(450, 232), Vector2(448, 214), Vector2(432, 204), Vector2(416, 214)])
	add_child(altar)
	var altar_gold = Polygon2D.new()
	altar_gold.color = Color(0.92, 0.78, 0.38, 0.85)
	altar_gold.polygon = PackedVector2Array([Vector2(418, 214), Vector2(446, 214), Vector2(432, 206)])
	add_child(altar_gold)

	var boss = WC.spawn_enemy_by_id(self, Vector2(432, 196), "kun_peng_can_ling", "Boss_KunPengCanLing")
	if boss:
		var poly = boss.get_node_or_null("Polygon2D")
		if poly:
			poly.scale = Vector2(1.5, 1.5)
		boss.connect("boss_died", Callable(WC, "on_boss_died"))
		boss.connect("boss_died", Callable(self, "_on_boss_died"))

	# ===== 隐藏秘藏（上层云石遗台）：极品灵石 ×1 =====
	WC.spawn_item_pickup(self, Vector2(332, 104), "spirit_stone_peak", 1)

	# 秘境压制修为：鲲鹏遗墟压到 realm 9
	call_deferred("_suppress_player", 9)
	call_deferred("_link_exit_portal")

	print("鲲鹏遗墟")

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

# 遗墟秘藏双保险：命名表 kun_peng_yi_xu 必掉鲲鹏羽，此处再补发一份防漏掉
func _on_boss_died():
	WC.spawn_item_pickup(self, Vector2(422, 218), "kun_peng_yu", 1)
