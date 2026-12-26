# 背景层 harness：主场景 / 12 套资源 / 真实 Portal 进房远景。
extends SceneTree

var _t := 0.0
var _step := 0
var _next := 0.6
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


func _process(delta: float) -> bool:
	_t += delta
	if _t < _next:
		return false
	match _step:
		0:
			_next = _t + 0.2
			var bg = _scene.get_node_or_null("WorldBackground")
			_check(bg != null and bg is CanvasLayer and bg.layer == -100 and bg.get_meta("style") == "dongsheng",
				"主场景挂载东胜远景层且位于世界后方")
			_check(bg.get_node_or_null("BackgroundMid") != null and bg.get_node_or_null("BackgroundNear") != null \
					and bool(bg.get_meta("layered")), "主场景启用天空/远山/近景三层视差")
			var manifest: Dictionary = load("res://assets/textures/backgrounds/manifest.json").data
			var bad := ""
			for style in manifest["styles"]:
				var host := Node2D.new()
				_scene.add_child(host)
				var layer = load("res://scripts/art/background_visual.gd").call("attach", host, style)
				var image = layer.get_node_or_null("BackgroundImage") if layer != null else null
				var mid = layer.get_node_or_null("BackgroundMid") if layer != null else null
				var near = layer.get_node_or_null("BackgroundNear") if layer != null else null
				if image == null or not (image.texture is Texture2D) or image.texture.get_size() != Vector2(480, 270) \
						or image.mouse_filter != Control.MOUSE_FILTER_IGNORE or mid == null or near == null \
						or mid.call("get_tile_count") != 3 or near.call("get_tile_count") != 3 \
						or mid.get_node("Tile0").texture.get_size() != Vector2(480, 270) \
						or near.get_node("Tile0").mouse_filter != Control.MOUSE_FILTER_IGNORE:
					bad = style
					break
				host.queue_free()
			_check(bad.is_empty(), "12 套 480×270 三层背景全部可挂载且不拦截输入" + ("" if bad.is_empty() else " → " + bad))
			var mid = bg.get_node("BackgroundMid")
			var near = bg.get_node("BackgroundNear")
			mid.call("update_scroll", 500.0)
			near.call("update_scroll", 500.0)
			_check(is_equal_approx(mid.call("get_scroll_x"), -60.0) and is_equal_approx(near.call("get_scroll_x"), -140.0) \
					and bg.get_node("BackgroundImage").position == Vector2.ZERO,
				"相机横移 500：远山 0.12× / 近景 0.28×，天空固定")
			var mid_before: float = mid.call("get_scroll_x")
			var near_before: float = near.call("get_scroll_x")
			mid.call("update_scroll", 500.0 + 480.0 / mid.call("get_parallax_factor"))
			near.call("update_scroll", 500.0 + 480.0 / near.call("get_parallax_factor"))
			_check(is_equal_approx(mid.call("get_scroll_x"), mid_before) \
					and is_equal_approx(near.call("get_scroll_x"), near_before),
				"中近层按 480px 周期无缝回卷")
			mid.call("update_scroll", 0.0)
			near.call("update_scroll", 0.0)
			_step = 1
		1:
			var portal = null
			for p in _scene.find_children("*", "Portal", true, false):
				if not String(p.get("target_scene")).is_empty() and p.get_parent() == _scene:
					portal = p
					break
			_check(portal != null, "找到主场景真实 Portal")
			if portal == null:
				print("[TEST] DONE: pass=%d fail=%d" % [_pass, _fail])
				return true
			portal.call("trigger")
			_next = _t + 0.25
			_step = 2
		2:
			var player = root.find_child("Player", true, false)
			var room = player.get_parent()
			_check(room != _scene and room.get_node_or_null("WorldBackground") != null,
				"真实 Portal 进房后房间自动获得背景层")
			_check(room.get_node_or_null("WorldBackground/BackgroundMid") != null \
					and room.get_node_or_null("WorldBackground/BackgroundNear") != null,
				"Portal 房间同样获得完整三层视差")
			print("[TEST] DONE: pass=%d fail=%d" % [_pass, _fail])
			return true
	return false
