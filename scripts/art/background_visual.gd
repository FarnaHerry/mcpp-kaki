# 场景远景层：CanvasLayer -100，固定 480×270；不拦截输入，不改变世界节点。
extends RefCounted

const MANIFEST := "res://assets/textures/backgrounds/manifest.json"
const DIR := "res://assets/textures/backgrounds/"
const NODE_NAME := "WorldBackground"


static func style_for(root: Node) -> String:
	var path := String(root.scene_file_path).to_lower()
	if path.is_empty() and root.get_script() != null:
		path = String(root.get_script().resource_path).to_lower()
	if "zixiao" in path or "leichi" in path:
		return "leichi"
	if "guixu" in path:
		return "water"
	if "penglai" in path:
		return "penglai"
	if "xiuluo" in path:
		return "xiuluo"
	if "youming_xuehai" in path or "blood_sea" in path:
		return "blood_sea"
	if "doushuai" in path:
		return "doushuai"
	if "kun_peng" in path:
		return "yunhai"
	if "difu" in path:
		return "difu"
	if "yunhai" in path:
		return "yunhai"
	if "lingxiao" in path or "da_lei_yin" in path:
		return "palace"
	if "tianjie" in path:
		return "tianjie"
	if "beijulu" in path or "xuanbing" in path or "bing_mu" in path:
		return "beijulu"
	if "longgong" in path or "cang_zhen" in path or "han_mo" in path:
		return "water"
	if "di_xin" in path:
		return "fire"
	if "dongtian" in path:
		return "dongtian"
	if "xiniuhe" in path:
		return "xiniuhe"
	if "nanzhanbu" in path or "da_yan_ta" in path:
		return "nanzhanbu"
	if "main" in path or "dongsheng" in path:
		return "dongsheng"
	return "cave"


static func attach(root: Node, style := "") -> CanvasLayer:
	if root == null or root.get_node_or_null(NODE_NAME) != null:
		return null
	if style.is_empty():
		style = style_for(root)
	if not ResourceLoader.exists(MANIFEST):
		return null
	var mres = load(MANIFEST)
	var data: Variant = mres.data if mres is JSON else null
	if not (data is Dictionary) or not data.get("styles", {}).has(style):
		return null
	var texture := load(DIR + String(data["styles"][style]["texture"])) as Texture2D
	if texture == null:
		return null
	var entry: Dictionary = data["styles"][style]
	var parallax_textures: Array[Texture2D] = []
	for key in ["sky_texture", "mid_texture", "near_texture"]:
		var path := DIR + String(entry.get(key, ""))
		var part := load(path) as Texture2D if entry.has(key) and ResourceLoader.exists(path) else null
		if part == null:
			parallax_textures.clear()
			break
		parallax_textures.append(part)
	var rates: Array = entry.get("parallax", [0.0, 0.12, 0.28])
	var layer := CanvasLayer.new()
	layer.name = NODE_NAME
	layer.layer = -100
	var image := TextureRect.new()
	image.name = "BackgroundImage"
	image.texture = texture
	image.size = Vector2(480, 270)
	image.mouse_filter = Control.MOUSE_FILTER_IGNORE
	layer.add_child(image)
	if parallax_textures.size() == 3 and rates.size() == 3:
		image.texture = parallax_textures[0]
		for i in range(1, 3):
			var parallax = load("res://scripts/art/parallax_layer.gd").new()
			parallax.name = "BackgroundMid" if i == 1 else "BackgroundNear"
			parallax.setup(parallax_textures[i], float(rates[i]))
			layer.add_child(parallax)
	layer.set_meta("layered", parallax_textures.size() == 3 and rates.size() == 3)
	root.add_child(layer)
	layer.set_meta("style", style)
	return layer
