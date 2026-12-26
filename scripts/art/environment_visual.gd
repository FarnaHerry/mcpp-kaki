# 环境循环像素层：按碰撞区域/雷柱尺寸平铺 manifest 帧，不参与伤害或碰撞。
# 素材缺失时不动原 Polygon2D；灭火仍可经父占位 visible 一并隐藏。
extends Node2D

const SCRIPT_PATH := "res://scripts/art/environment_visual.gd"
const MANIFEST := "res://assets/textures/environment/manifest.json"
const SHEET := "res://assets/textures/environment/environment_sheet.png"
const NODE_NAME := "EnvironmentFx"
const BOLT_NAME := "LightningFx"
const TRIBULATION_NAME := "TribulationFx"

var _sheet: Texture2D = null
var _info: Dictionary = {}
var _effect_id := ""
var _tiles: Array[Sprite2D] = []
var _tile_sizes: Array[Vector2] = []
var _frames: Array = []
var _frame := 0
var _clock := 0.0
var _enabled := false
var _struck := false


static func attach(area: Node, effect_id: String) -> Node2D:
	if area == null or area.find_child(NODE_NAME, true, false) != null:
		return null
	var size := Vector2.ZERO
	for child in area.get_children():
		if child is CollisionShape2D and child.shape is RectangleShape2D:
			size = child.shape.size
			break
	var host: Node = area
	var origin := -size * 0.5
	for child in area.get_children():
		if child is Polygon2D and not child.polygon.is_empty():
			if size == Vector2.ZERO:
				var bounds := _polygon_bounds(child.polygon)
				size = bounds.size
				origin = bounds.position
			host = child
			break
	if size.x <= 0.0 or size.y <= 0.0:
		return null
	var vis := _create(host, effect_id, size, origin, NODE_NAME, -1)
	if vis != null and host is Polygon2D:
		host.polygon = PackedVector2Array()
	return vis


static func attach_bolt(host: Polygon2D, domain: bool = false, struck: bool = false) -> Node2D:
	if host == null or host.polygon.is_empty() or host.get_node_or_null(BOLT_NAME) != null:
		return null
	var bounds := _polygon_bounds(host.polygon)
	var effect_id := "thunder_strike" if struck else "thunder_warn"
	var vis := _create(host, effect_id, bounds.size, bounds.position, BOLT_NAME, 20)
	if vis != null:
		vis._struck = struck
		if domain:
			vis.modulate = Color(0.86, 0.72, 1.0, 1.0)
		host.polygon = PackedVector2Array()
	return vis


static func attach_player(player: Node) -> Node2D:
	if player == null or player.get_node_or_null(TRIBULATION_NAME) != null:
		return null
	return _create(player, "tribulation", Vector2(32, 32), Vector2(-16, -28), TRIBULATION_NAME, 15)


static func _polygon_bounds(points: PackedVector2Array) -> Rect2:
	var min_pt := points[0]
	var max_pt := points[0]
	for p in points:
		min_pt = min_pt.min(p)
		max_pt = max_pt.max(p)
	return Rect2(min_pt, max_pt - min_pt)


static func _create(host: Node, effect_id: String, size: Vector2, origin: Vector2,
		node_name: String, layer: int) -> Node2D:
	if not ResourceLoader.exists(MANIFEST) or not ResourceLoader.exists(SHEET):
		return null
	var mres = load(MANIFEST)
	var data: Variant = mres.data if mres is JSON else null
	if not (data is Dictionary) or not data.get("effects", {}).has(effect_id):
		return null
	var sheet := load(SHEET) as Texture2D
	if sheet == null:
		return null
	var vis: Node2D = (load(SCRIPT_PATH) as GDScript).new()
	vis.name = node_name
	vis._sheet = sheet
	vis._effect_id = effect_id
	vis._info = data["effects"][effect_id]
	vis.z_index = layer
	var count := int(vis._info["count"])
	for y in range(0, int(ceilf(size.y)), 32):
		for x in range(0, int(ceilf(size.x)), 32):
			var tile_size := Vector2(minf(32.0, size.x - x), minf(32.0, size.y - y))
			var tile := Sprite2D.new()
			tile.name = "Tile%d" % vis._tiles.size()
			tile.centered = true
			tile.position = origin + Vector2(x, y) + tile_size * 0.5
			vis.add_child(tile)
			vis._tiles.append(tile)
			vis._tile_sizes.append(tile_size)
	vis._enabled = count > 0 and not vis._tiles.is_empty()
	vis._rebuild_frames()
	host.add_child(vis)
	return vis


func _process(delta: float) -> void:
	if not _enabled:
		return
	_clock += delta * float(_info.get("fps", 10))
	var previous := _frame
	while _clock >= 1.0:
		_clock -= 1.0
		_frame = (_frame + 1) % int(_info["count"])
	if _frame != previous:
		_apply_frame()


func _rebuild_frames() -> void:
	_frames.clear()
	if _sheet == null or _info.is_empty():
		return
	for i in range(_tiles.size()):
		var tile_frames: Array[AtlasTexture] = []
		for col in range(int(_info["count"])):
			var at := AtlasTexture.new()
			at.atlas = _sheet
			var source_y := int(_info["row"]) * 32
			# 矮岩浆池从帧底取样：保留液面与火焰根部，而不是只露出顶部余烬。
			if _effect_id == "fire" and _tile_sizes[i].y < 32.0:
				source_y += int(32.0 - _tile_sizes[i].y)
			at.region = Rect2(col * 32, source_y, _tile_sizes[i].x, _tile_sizes[i].y)
			at.filter_clip = true
			tile_frames.append(at)
		_frames.append(tile_frames)
	_apply_frame()


func _apply_frame() -> void:
	for i in range(mini(_tiles.size(), _frames.size())):
		if _frame < _frames[i].size():
			_tiles[i].texture = _frames[i][_frame]


func set_struck(value: bool) -> void:
	if _struck == value:
		return
	_struck = value
	_effect_id = "thunder_strike" if value else "thunder_warn"
	var data: Dictionary = load(MANIFEST).data
	_info = data["effects"][_effect_id]
	_frame = 0
	_clock = 0.0
	_rebuild_frames()


func set_active(value: bool) -> void:
	_enabled = value
	visible = value


func is_enabled() -> bool:
	return _enabled


func is_struck() -> bool:
	return _struck


func get_effect_id() -> String:
	return _effect_id


func get_frame_index() -> int:
	return _frame


func get_tile_count() -> int:
	return _tiles.size()
