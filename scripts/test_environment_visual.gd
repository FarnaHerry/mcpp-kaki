# 环境/渡劫 FX harness：7 类素材、真实区域自动接线、平铺尺寸、循环、灭火、雷柱与三灾玩家层。
extends SceneTree

const ENV = preload("res://scripts/art/environment_visual.gd")

var _t := 0.0
var _step := 0
var _pass := 0
var _fail := 0
var _scene: Node = null


func _initialize():
	_scene = load("res://scenes/main.tscn").instantiate()
	root.add_child(_scene)
	current_scene = _scene


func _check(cond: bool, msg: String) -> void:
	if cond:
		_pass += 1
		print("[PASS] ", msg)
	else:
		_fail += 1
		print("[FAIL] ", msg)


func _make_zone(script_path: String, zone_name: String, size: Vector2) -> Node:
	var area = load(script_path).new()
	area.name = zone_name
	var shape := CollisionShape2D.new()
	shape.name = "CollisionShape2D"
	var rect := RectangleShape2D.new()
	rect.size = size
	shape.shape = rect
	area.add_child(shape)
	var poly := Polygon2D.new()
	poly.name = "Placeholder"
	poly.polygon = PackedVector2Array([
		-size * 0.5, Vector2(size.x * 0.5, -size.y * 0.5), size * 0.5, Vector2(-size.x * 0.5, size.y * 0.5)
	])
	area.add_child(poly)
	_scene.add_child(area)
	return area


func _fx(owner: Node, node_name: String = "EnvironmentFx") -> Node:
	return owner.find_child(node_name, true, false)


func _process(_delta: float) -> bool:
	if _step == 0:
		_step = 1
		return false
	if _step != 1:
		return false
	_step = 2

	var manifest: Dictionary = load("res://assets/textures/environment/manifest.json").data
	var sheet = load("res://assets/textures/environment/environment_sheet.png")
	var total := 0
	for info in manifest["effects"].values():
		total += int(info["count"])
	_check(manifest["effects"].size() == 7 and total == 38 and sheet.get_size() == Vector2(192, 224),
		"7 类 38 帧环境素材与 192×224 图集契约")

	var fire = _make_zone("res://scripts/zones/fire_zone.gd", "TestFire", Vector2(50, 24))
	var fire_fx = _fx(fire)
	_check(fire_fx != null and fire_fx.call("get_effect_id") == "fire" and fire_fx.call("get_tile_count") == 2 \
			and fire_fx.get_node("Tile0").texture.region.position.y == 8,
		"真实 FireZone 自动挂载 50×24 岩浆平铺层并从帧底取样")
	_check(fire.get_node("Placeholder").polygon.is_empty() and fire.get_node("CollisionShape2D").shape.size == Vector2(50, 24),
		"岩浆只清占位，碰撞尺寸不变")
	var old_frame := int(fire_fx.call("get_frame_index"))
	fire_fx.call("_process", 0.11)
	_check(int(fire_fx.call("get_frame_index")) == (old_frame + 1) % 6, "岩浆循环帧按 fps 推进")
	fire_fx.call("_process", 1.0)
	_check(not fire_fx.is_queued_for_deletion() and int(fire_fx.call("get_frame_index")) == (old_frame + 11) % 6,
		"环境循环跨多帧回收无 queue_free 且帧号回卷")
	fire.call("extinguish")
	_check(fire.call("is_extinguished") and not fire_fx.is_visible_in_tree(), "芭蕉扇灭火同时隐藏动态岩浆")

	var cold = _make_zone("res://scripts/zones/cold_zone.gd", "TestCold", Vector2(70, 40))
	var water = _make_zone("res://scripts/zones/no_fly_zone.gd", "TestWater", Vector2(100, 140))
	_check(_fx(cold) != null and _fx(cold).call("get_effect_id") == "cold" and _fx(cold).call("get_tile_count") == 6,
		"极寒区使用霜雾雪粒并按尾部尺寸裁切平铺")
	_check(_fx(water) != null and _fx(water).call("get_effect_id") == "water" and _fx(water).call("get_tile_count") == 20,
		"弱水区自动使用完整水域波纹动画")

	var wind := _make_zone("res://scripts/zones/no_fly_zone.gd", "TestWind", Vector2(90, 420))
	# 改用显式 wind 接线复测通用入口；先移除 NoFly 自动水层，模拟云海原始 Area2D。
	var water_layer = _fx(wind)
	water_layer.get_parent().polygon = PackedVector2Array([
		Vector2(-45, -210), Vector2(45, -210), Vector2(45, 210), Vector2(-45, 210)
	])
	water_layer.free()
	var wind_fx = ENV.attach(wind, "wind")
	_check(wind_fx != null and wind_fx.call("get_tile_count") == 42 and _wind_tail_valid(wind_fx),
		"云海 90×420 罡风带使用 42 个裁切 tile")

	var bolt := Polygon2D.new()
	bolt.name = "TestBolt"
	bolt.polygon = PackedVector2Array([Vector2(-14, -60), Vector2(14, -60), Vector2(14, 140), Vector2(-14, 140)])
	_scene.add_child(bolt)
	var bolt_fx = ENV.attach_bolt(bolt)
	bolt_fx.call("set_struck", true)
	_check(bolt_fx.call("get_tile_count") == 7 and bolt_fx.call("is_struck") \
			and bolt_fx.call("get_effect_id") == "thunder_strike" and bolt.polygon.is_empty(),
		"200px 雷柱从预警切至折线劈落动画")

	var player = root.find_child("Player", true, false)
	var tribulation = ENV.attach_player(player)
	_check(tribulation != null and tribulation.name == "TribulationFx" and ENV.attach_player(player) == null,
		"渡劫三灾玩家层挂载且重复调用幂等")

	var fallback := _make_zone("res://scripts/zones/no_fly_zone.gd", "TestFallback", Vector2(32, 32))
	var old_water = _fx(fallback)
	old_water.get_parent().polygon = PackedVector2Array([
		Vector2(-16, -16), Vector2(16, -16), Vector2(16, 16), Vector2(-16, 16)
	])
	old_water.free()
	var missing = ENV.attach(fallback, "unknown_effect")
	_check(missing == null and not fallback.get_node("Placeholder").polygon.is_empty(),
		"未知环境效果保留原占位回退")

	print("[TEST] DONE: pass=%d fail=%d" % [_pass, _fail])
	return true


func _wind_tail_valid(fx: Node) -> bool:
	return fx.call("get_effect_id") == "wind" and fx.get_node("Tile41").texture.region.size == Vector2(26, 4)
