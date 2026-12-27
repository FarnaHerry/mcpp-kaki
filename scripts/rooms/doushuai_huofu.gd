# 兜率火府（天界·兜率宫丹炉旁真仙秘境，Portal 房间模式，realm 10）
# 入口丹廊（火灵童子）→ 两座丹火岩浆池（FireZone，上方单向铜踏台跨跃）
# → 中央炼台（铜炉卫×2 + 太清丹台精英·厚甲铜炉卫，上方藏丹高台隐匿极品灵石）
# → 炉灵殿（火灵童子 + 太清炉灵 Boss x=432，命名掉落表 doushuai_huofu 必掉九转金丹 + 太清火莲）。
extends Node2D

const WC = preload("res://scripts/world_common.gd")
const FIRE_ZONE = preload("res://scripts/zones/fire_zone.gd")

func _make_fire(x: float, y: float, w: float, h: float, fname: String, frac := 0.06):
	var fz = FIRE_ZONE.new()
	fz.name = fname
	fz.position = Vector2(x, y)
	fz.set("damage_frac", frac)
	var shape = CollisionShape2D.new()
	var rect = RectangleShape2D.new()
	rect.size = Vector2(w, h)
	shape.shape = rect
	fz.add_child(shape)
	# 丹火岩浆视觉（芭蕉扇可灭）
	var vis = Polygon2D.new()
	vis.color = Color(1.0, 0.38, 0.1, 0.9)
	vis.polygon = PackedVector2Array([Vector2(-w/2, -h/2), Vector2(w/2, -h/2), Vector2(w/2, h/2), Vector2(-w/2, h/2)])
	fz.add_child(vis)
	add_child(fz)
	return fz

func _ready():
	WC.make_landmark(self, 196, 30, "兜率火府", Color(0.95, 0.72, 0.98, 1))

	# 丹火岩浆池×2（被高处单向铜踏台与中央炼台隔开）
	_make_fire(140, 240, 64, 24, "MagmaPool0")
	_make_fire(340, 240, 64, 24, "MagmaPool1")

	# 火灵童子×2（远程丹火弹，realm 10）
	WC.spawn_enemy_by_id(self, Vector2(82, 206), "huo_ling_tong_zi", "HuoLingTongZi0")
	WC.spawn_enemy_by_id(self, Vector2(392, 206), "huo_ling_tong_zi", "HuoLingTongZi1")

	# 铜炉卫×2（重甲近战，realm 10）
	WC.spawn_enemy_by_id(self, Vector2(198, 206), "tong_lu_wei", "TongLuWei0")
	WC.spawn_enemy_by_id(self, Vector2(282, 206), "tong_lu_wei", "TongLuWei1")

	# 精英铜炉卫（厚甲词缀，镇守太清丹台）
	WC.spawn_enemy_by_id(self, Vector2(240, 126), "tong_lu_wei", "TongLuWeiElite", 1, "hou_jia")

	# 太清炉灵 Boss（realm 10；必掉九转金丹 + 太清火莲）
	var boss = WC.spawn_enemy_by_id(self, Vector2(432, 200), "tai_qing_lu_ling", "Boss_TaiQingLuLing")
	boss.get_node("Polygon2D").scale = Vector2(1.45, 1.45)
	boss.connect("boss_died", Callable(WC, "on_boss_died"))
	boss.connect("boss_died", Callable(self, "_on_boss_died"))

	# 隐藏秘藏（藏丹高台）：极品灵石×1
	WC.spawn_item_pickup(self, Vector2(240, 84), "spirit_stone_peak", 1)

	# 秘境压制修为：兜率火府压到 realm 10
	call_deferred("_suppress_player", 10)
	call_deferred("_link_exit_portal")

	print("兜率火府")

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

# 炉灵殿秘藏双保险：命名掉落表 doushuai_huofu 之外再补发一份九转金丹与太清火莲
func _on_boss_died():
	WC.spawn_item_pickup(self, Vector2(418, 214), "jiu_zhuan_jin_dan", 1)
	WC.spawn_item_pickup(self, Vector2(436, 214), "tai_qing_huo_lian", 1)
