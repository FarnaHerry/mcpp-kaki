# 480px 循环视差层：3 张水平首尾相接，只跟随相机横移；位于固定 CanvasLayer 内。
extends Node2D

var _factor := 0.0
var _scroll_x := 0.0
var _tiles: Array[TextureRect] = []


func setup(texture: Texture2D, factor: float) -> void:
	_factor = factor
	for i in range(3):
		var tile := TextureRect.new()
		tile.name = "Tile%d" % i
		tile.texture = texture
		tile.size = Vector2(480, 270)
		tile.mouse_filter = Control.MOUSE_FILTER_IGNORE
		add_child(tile)
		_tiles.append(tile)
	update_scroll(0.0)


func _process(_delta: float) -> void:
	if not is_inside_tree():
		return
	var camera := get_viewport().get_camera_2d()
	if camera != null:
		update_scroll(camera.get_screen_center_position().x)


func update_scroll(camera_x: float) -> void:
	_scroll_x = -fposmod(camera_x * _factor, 480.0)
	for i in range(_tiles.size()):
		_tiles[i].position = Vector2(_scroll_x + (i - 1) * 480.0, 0.0)


func get_scroll_x() -> float:
	return _scroll_x


func get_parallax_factor() -> float:
	return _factor


func get_tile_count() -> int:
	return _tiles.size()
