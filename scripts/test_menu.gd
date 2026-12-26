# 验证 GameMenu: ESC 开关、Q/E 翻页到设置页、设置页被选中行时 Q/E 仍可翻页（回归）、ESC 关闭
extends SceneTree

var _t := 0.0
var _next := 1.0
var _step := 0
var _fail := 0

func _initialize():
	var scene = load("res://scenes/main.tscn").instantiate()
	root.add_child(scene)
	current_scene = scene
	print("[TEST] main scene loaded")

func _press(action: String):
	Input.action_press(action)
	Input.action_release(action)

func _press_key(code: int):
	# 翻页走 _input 原始键码（Q/E），不用 action；仅按下（同帧释放会吞掉 _input 派发）
	var ev := InputEventKey.new()
	ev.keycode = code
	ev.physical_keycode = code
	ev.pressed = true
	Input.parse_input_event(ev)

func _check(cond: bool, msg: String):
	if cond:
		print("[PASS] ", msg)
	else:
		_fail += 1
		print("[FAIL] ", msg)

func _scan(n: Node, s: String) -> bool:
	if n is Label and String(n.text).contains(s):
		return true
	for c in n.get_children():
		if _scan(c, s):
			return true
	return false

func _has_label(s: String) -> bool:
	var menu = root.find_child("GameMenu", true, false)
	return menu != null and _scan(menu, s)

func _process(delta) -> bool:
	_t += delta
	if _t < _next:
		return false
	_next = _t + 0.3

	match _step:
		0:
			_press("menu")
			print("[TEST] ESC open: paused=", paused, " (expect true)")
			_step = 1
		1, 2, 3, 4, 5, 6, 7, 8: # 背包经熔炼炉到任务页
			_press_key(KEY_E)
			_step += 1
		9:
			_check(_has_label("—— 任务 ——"), "熔炼炉之后为任务页")
			_press_key(KEY_E)
			_step = 10
		10:
			_check(_has_label("—— 设置 ——"), "设置页打开")
			_press("down") # 选语言行（sel=1）——正是此前拦截 Q/E 的行
			_step = 11
		11:
			_check(_has_label("—— 设置 ——"), "设置页仍在（sel=1 语言行）")
			_press_key(KEY_E) # 回归：被选中行时 Q/E 翻页必须生效（设置 → 图鉴）
			_step = 12
		12:
			_check(not _has_label("—— 设置 ——"), "Q/E 在被选中的音量/语言行仍可翻页（离开设置）")
			_check(_has_label("—— 图鉴 ——"), "从设置页翻到图鉴页")
			_step = 13
		13:
			_press("menu") # ESC 关闭（I 背包独立键已移除）
			print("[TEST] ESC close: paused=", paused, " (expect false)")
			_step = 14
		14:
			print("[TEST] final state: paused=", paused, " (expect false)")
			if _fail == 0:
				print("[TEST] DONE")
			else:
				print("[TEST] ", _fail, " FAILURES")
			return true
	return false
