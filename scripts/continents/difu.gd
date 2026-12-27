# 地府·黄泉路（design/cultivation-realms.md §五 地府体系）
# 判官（查生死簿）+ 生死簿（改簿划名）+ 还阳出口（全场景切换回主场景检查点）。
extends Node2D

const WC = preload("res://scripts/world_common.gd")
const GATE_SCRIPT = preload("res://scripts/gates/scene_gate.gd")
const XUEHAI_SCENE = "res://scenes/continents/youming_xuehai.tscn"
const XUEHAI_SPAWN = Vector2(150, 200)
const XUEHAI_GATE_POS = Vector2(75, 210)
const XUEHAI_PROMPT = "[↑] 沉入幽冥血海"

var _xuehai_inside := false
var _xuehai_flash_t := 0.0

func _ready():
	call_deferred("_setup")

func _input(event):
	WC.handle_input(self, event)

func _process(delta):
	if _xuehai_flash_t > 0.0:
		_xuehai_flash_t -= delta
		if _xuehai_flash_t <= 0.0:
			_emit_prompt(XUEHAI_PROMPT if _xuehai_inside else "")
	if _xuehai_inside and Input.is_action_just_pressed("up"):
		_enter_xuehai()

func _emit_prompt(text: String):
	var bus = get_node_or_null("SignalBus")
	if bus:
		bus.emit_signal("interaction_prompt", text, text != "")

func _on_xuehai_entered(body: Node):
	if body.name != "Player":
		return
	if body.global_position.distance_to(XUEHAI_GATE_POS) > 48.0:
		return
	_xuehai_inside = true
	_emit_prompt(XUEHAI_PROMPT)

func _on_xuehai_exited(body: Node):
	if body.name != "Player" or not _xuehai_inside:
		return
	_xuehai_inside = false
	if body.get_parent() != get_parent():
		return
	_emit_prompt("")

func _enter_xuehai():
	var cm = get_node_or_null("ContinentManager")
	if cm and bool(cm.call("travel_to_direct", "youming_xuehai")):
		_xuehai_inside = false
		return
	var gm = get_node_or_null("GameManager")
	if gm:
		var p = gm.call("get_player")
		var realm = -1
		if p and p.has_method("get_cultivation"):
			var cult = p.call("get_cultivation")
			if cult:
				realm = int(cult.call("get_realm_index"))
		if realm >= 0 and realm < 8:
			_emit_prompt("血煞滔天，大乘方可沉入幽冥血海")
			_xuehai_flash_t = 2.5
			return
		_xuehai_inside = false
		gm.call("request_scene_change", XUEHAI_SCENE, XUEHAI_SPAWN)

func _setup():
	var ctx = WC.setup(self)

	# 黄泉路背景（昏暗幽冥）
	var sky = Polygon2D.new()
	sky.color = Color(0.08, 0.08, 0.12, 1)
	sky.polygon = PackedVector2Array([Vector2(-20, -20), Vector2(500, -20), Vector2(500, 300), Vector2(-20, 300)])
	sky.z_index = -10
	add_child(sky)

	# 地（黄泉土）+ 左右墙
	WC.make_ground(self, -20, 500, 238)
	WC.make_wall(self, -14, 40, 270, Color(0.15, 0.12, 0.18, 1))
	WC.make_wall(self, 494, 40, 270, Color(0.15, 0.12, 0.18, 1))

	WC.make_landmark(self, 120, 60, "地府 · 黄泉路", Color(0.6, 0.5, 0.9, 1))

	# 幽冥血海入口（黄泉路西端血门，↑ 沉入幽冥血海）
	WC.make_landmark(self, 28, 152, "幽冥血海", Color(0.95, 0.3, 0.32, 1))
	var xh_gate = Area2D.new()
	xh_gate.name = "XueHaiGate"
	xh_gate.position = XUEHAI_GATE_POS
	xh_gate.set_collision_layer_value(1, false)
	xh_gate.set_collision_mask_value(3, true)
	var xhs = CollisionShape2D.new()
	var xhr = RectangleShape2D.new()
	xhr.size = Vector2(32, 74)
	xhs.shape = xhr
	xh_gate.add_child(xhs)
	var xhv = Polygon2D.new()
	xhv.color = Color(0.82, 0.14, 0.18, 0.95)
	xhv.polygon = PackedVector2Array([Vector2(-7, -18), Vector2(7, -18), Vector2(7, 18), Vector2(-7, 18)])
	xh_gate.add_child(xhv)
	var xht = Polygon2D.new()
	xht.color = Color(1.0, 0.42, 0.32, 0.75)
	xht.polygon = PackedVector2Array([Vector2(-4, -14), Vector2(4, -14), Vector2(4, 14), Vector2(-4, 14)])
	xh_gate.add_child(xht)
	xh_gate.connect("body_entered", Callable(self, "_on_xuehai_entered"))
	xh_gate.connect("body_exited", Callable(self, "_on_xuehai_exited"))
	add_child(xh_gate)

	# 彼岸花（红点装饰，黄泉路特征）
	for i in range(5):
		var flower = Polygon2D.new()
		flower.color = Color(0.75, 0.15, 0.2, 1)
		var px = 80 + i * 80
		flower.polygon = PackedVector2Array([Vector2(px, 230), Vector2(px + 6, 222), Vector2(px + 12, 230)])
		add_child(flower)

	# 判官（查生死簿）
	var judge = ClassDB.instantiate("UnderworldInteractNode")
	judge.name = "Panguan"
	judge.position = Vector2(150, 205)
	judge.set("mode", 0) # MODE_INSPECT
	add_child(judge)

	# 秦广王（审判：一殿初审核对生死簿）
	var qin = ClassDB.instantiate("UnderworldInteractNode")
	qin.name = "QinGuangWang"
	qin.position = Vector2(230, 205)
	qin.set("mode", 2) # MODE_TRIAL
	add_child(qin)

	# 生死簿（改簿划名 → 免死一次 + 阴寿豁免）
	var book = ClassDB.instantiate("UnderworldInteractNode")
	book.name = "ShengSiBo"
	book.position = Vector2(330, 205)
	book.set("mode", 1) # MODE_AMEND
	add_child(book)

	# 还阳出口（场景门，↑ 触发）
	var gate = GATE_SCRIPT.new()
	gate.name = "HuanYangGate"
	gate.position = Vector2(445, 210)
	gate.set("gm_method", "huan_yang")
	gate.set("prompt", "[↑] 还阳")
	var gs = CollisionShape2D.new()
	var gr = RectangleShape2D.new()
	gr.size = Vector2(32, 70)
	gs.shape = gr
	gate.add_child(gs)
	var vis = Polygon2D.new()
	vis.color = Color(0.85, 0.9, 0.5, 1)
	vis.polygon = PackedVector2Array([Vector2(-6, -16), Vector2(6, -16), Vector2(6, 16), Vector2(-6, 16)])
	gate.add_child(vis)
	add_child(gate)
