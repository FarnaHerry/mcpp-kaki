# 城镇/过渡带静态素材层：position 表示素材底边锚点，纯视觉，无碰撞与交互。
extends RefCounted

const MANIFEST := "res://assets/textures/town/manifest.json"
const DIR := "res://assets/textures/town/"


static func attach(root: Node, kind: String, pos: Vector2, z := 0) -> Sprite2D:
	if root == null or not ResourceLoader.exists(MANIFEST):
		return null
	var mres = load(MANIFEST)
	var data: Variant = mres.data if mres is JSON else null
	if not (data is Dictionary):
		return null
	var sprites: Dictionary = data.get("sprites", {})
	if not sprites.has(kind):
		return null
	var entry: Dictionary = sprites[kind]
	var path := DIR + String(entry["texture"])
	if not ResourceLoader.exists(path):
		return null
	var texture := load(path) as Texture2D
	if texture == null:
		return null
	var sprite := Sprite2D.new()
	sprite.name = "TownVisual_" + kind
	sprite.texture = texture
	sprite.centered = false
	var anchor: Array = entry["anchor"]
	sprite.offset = -Vector2(float(anchor[0]), float(anchor[1]))
	sprite.position = pos
	sprite.z_index = z
	sprite.set_meta("town_visual", kind)
	root.add_child(sprite)
	return sprite
