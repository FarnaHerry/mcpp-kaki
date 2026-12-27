# 任务系统端到端：真实 NPC 对话、击杀/采集、交付、奖励幂等、存档与旅行桥、菜单页。
extends SceneTree

const WC = preload("res://scripts/world_common.gd")

var _t := 0.0
var _next := 0.5
var _step := 0
var _pass := 0
var _fail := 0
var _scene: Node = null
var _before_xp := 0
var _before_stones := 0
var _before_pills := 0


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


func _player() -> Node:
	return root.find_child("Player", true, false)


func _gm() -> Node:
	return current_scene.get_node_or_null("GameManager") if current_scene != null else null


func _quests() -> Node:
	var gm = _gm()
	return gm.call("get_quests") if gm != null else null


func _currency() -> Node:
	return current_scene.find_child("CurrencySystem", true, false)


func _press(action: String) -> void:
	Input.action_press(action)


func _release(action: String) -> void:
	Input.action_release(action)


func _press_key(code: int) -> void:
	var ev := InputEventKey.new()
	ev.keycode = code
	ev.physical_keycode = code
	ev.pressed = true
	Input.parse_input_event(ev)


func _scan(n: Node, text: String) -> bool:
	if n is Label and String(n.text).contains(text):
		return true
	for c in n.get_children():
		if _scan(c, text):
			return true
	return false


func _has_menu_label(text: String) -> bool:
	var menu = root.find_child("GameMenu", true, false)
	return menu != null and _scan(menu, text)


func _finish() -> bool:
	print("[TEST] DONE: pass=%d fail=%d" % [_pass, _fail])
	var path := ProjectSettings.globalize_path("user://savegames/quest_test.cfg")
	if FileAccess.file_exists(path):
		DirAccess.remove_absolute(path)
	return true


func _process(delta: float) -> bool:
	_t += delta
	if _t < _next:
		return false
	_next = _t + 0.16
	paused = false
	var q = _quests()
	var p = _player()
	if q == null or p == null:
		return false

	match _step:
		0:
			_check(q.call("get_quest_list", false).size() == 10, "quests.json 加载 10 条任务定义")
			_check(q.call("get_quest_state", "luoxia_exterminate") == 0, "任务初始为未接取")
			var npc = _scene.get_node_or_null("Quest_luoxia_exterminate")
			_check(npc != null and npc.get_node_or_null("QuestMarker") != null, "落霞村真实任务 NPC 与状态标记已创建")
			p.call("get_cultivation").call("set_realm", 2) # 避开凡人 9 点修为封顶，核对精确奖励增量
			p.global_position = npc.global_position + Vector2(0, 10)
			npc.call("_on_body_entered", p)
			_press("interact")
		1:
			_release("interact")
			var npc = _scene.get_node("Quest_luoxia_exterminate")
			_check(npc.call("is_overlay_open") and "山魈" in npc.call("get_current_line"), "NPC 首轮对话展示任务接取文本")
			_press("interact")
		2:
			_release("interact")
			_press("interact") # 第二行后关闭，触发接取
		3:
			_release("interact")
			_check(q.call("get_quest_state", "luoxia_exterminate") == 1, "对话结束后接取村外除患")
			var enemy = WC.spawn_enemy_by_id(_scene, Vector2(60, 210), "shan_xiao", "QuestShanXiao")
			enemy.call("take_damage", 999.0, p)
			_check(q.call("get_progress", "luoxia_exterminate") == 1 and q.call("get_quest_state", "luoxia_exterminate") == 2,
				"击杀目标后进度 1/1 且转为可交付")
			var npc = _scene.get_node("Quest_luoxia_exterminate")
			npc.call("_on_body_entered", p)
			_press("interact")
		4:
			_release("interact")
			var npc = _scene.get_node("Quest_luoxia_exterminate")
			_check("谢礼" in npc.call("get_current_line"), "可交付对话切换为完成文本")
			_before_xp = int(p.call("get_cultivation").call("get_spiritual_energy"))
			_before_stones = int(_currency().call("get_total"))
			_before_pills = int(p.call("get_inventory").call("get_item_count", "healing_pill"))
			_press("interact")
		5:
			_release("interact")
			_check(q.call("get_quest_state", "luoxia_exterminate") == 3, "交付对话结束完成任务")
			_check(int(p.call("get_cultivation").call("get_spiritual_energy")) == _before_xp + 30 \
					and int(_currency().call("get_total")) == _before_stones + 20 \
					and int(p.call("get_inventory").call("get_item_count", "healing_pill")) == _before_pills + 1,
				"任务奖励同时发放修为、灵石与物品")
			q.call("advance_quest", "luoxia_exterminate")
			q.call("turn_in_quest", "luoxia_exterminate")
			_check(int(p.call("get_cultivation").call("get_spiritual_energy")) == _before_xp + 30 \
					and int(_currency().call("get_total")) == _before_stones + 20 \
					and int(p.call("get_inventory").call("get_item_count", "healing_pill")) == _before_pills + 1,
				"重复交付不会重复发奖")
			_check(q.call("accept_quest", "herb_gathering"), "可接取采集任务")
		6:
			p.call("pickup_item", "zhi_xue_cao", 2)
			_check(q.call("get_progress", "herb_gathering") == 2 and q.call("get_quest_state", "herb_gathering") == 1,
				"拾取两株止血草，采集进度 2/3")
			p.call("get_inventory").call("remove_item", "zhi_xue_cao", 1)
			_check(q.call("get_progress", "herb_gathering") == 1, "任务物被移除后采集进度同步下降")
			p.call("pickup_item", "zhi_xue_cao", 2)
			_check(q.call("get_quest_state", "herb_gathering") == 2, "补足三株后采集任务可交付")
			# 填满剩余格子：领奖应先失败，且不扣三株任务物。
			var inv = p.call("get_inventory")
			for i in range(int(inv.call("get_capacity"))):
				if inv.call("get_slot", i).is_empty():
					inv.call("set_slot", i, "iron_sword", 1)
			_before_xp = int(p.call("get_cultivation").call("get_spiritual_energy"))
			_before_stones = int(_currency().call("get_total"))
			_check(not q.call("turn_in_quest", "herb_gathering"), "背包无空位时交付失败")
			_check(q.call("get_quest_state", "herb_gathering") == 2 \
					and int(inv.call("get_item_count", "zhi_xue_cao")) == 3 \
					and int(p.call("get_cultivation").call("get_spiritual_energy")) == _before_xp \
					and int(_currency().call("get_total")) == _before_stones,
				"领奖失败保持可交付，不扣任务物且不发其他奖励")
			for i in range(int(inv.call("get_capacity"))):
				var slot: Dictionary = inv.call("get_slot", i)
				if slot.get("id", "") == "iron_sword":
					inv.call("set_slot", i, "", 0)
					break
			_check(q.call("turn_in_quest", "herb_gathering"), "腾出背包后采集任务交付成功")
		7:
			_check(q.call("get_quest_state", "herb_gathering") == 3 \
					and int(p.call("get_inventory").call("get_item_count", "zhi_xue_cao")) == 0,
				"采集交付消耗三株任务物并完成任务")
			_check(int(p.call("get_inventory").call("get_item_count", "qi_pill")) == 1 \
					and int(p.call("get_cultivation").call("get_spiritual_energy")) == _before_xp + 40 \
					and int(_currency().call("get_total")) == _before_stones + 15,
				"采集奖励只发一份聚气丹、40 修为与 15 灵石（实际 丹=%d 修为=%d 灵石=%d）" % [
					int(p.call("get_inventory").call("get_item_count", "qi_pill")),
					int(p.call("get_cultivation").call("get_spiritual_energy")), int(_currency().call("get_total"))])
			_gm().call("save_game", "quest_test")
			var saved: Dictionary = q.call("save_to_dict")
			_check(saved.has("luoxia_exterminate") and saved.has("herb_gathering"), "两条任务均进入 quests 存档段")
			q.call("load_from_dict", {})
			_check(q.call("get_quest_state", "luoxia_exterminate") == 0 and q.call("get_quest_state", "herb_gathering") == 0,
				"测试清空内存任务状态")
			_gm().call("load_game", "quest_test")
		8:
			_check(q.call("get_quest_state", "luoxia_exterminate") == 3 and q.call("get_quest_state", "herb_gathering") == 3,
				"读档恢复两条已完成任务")
			_check(q.call("get_progress", "luoxia_exterminate") == 1 and q.call("get_progress", "herb_gathering") == 3,
				"读档保留最终目标进度")
			var cm = current_scene.find_child("ContinentManager", true, false)
			p.call("get_cultivation").call("set_realm", 3) # 西牛贺洲金丹门槛
			_check(cm != null and cm.call("travel_to_direct", "xiniuhe"), "触发真实跨场景旅行")
			_next = _t + 0.8
		9:
			q = _quests()
			_check(q != null and q.call("get_quest_state", "luoxia_exterminate") == 3 \
					and q.call("get_quest_state", "herb_gathering") == 3,
				"新场景 GameManager 经旅行桥恢复任务状态")
			_press("menu")
		10:
			_release("menu")
			for i in range(8):
				_press_key(KEY_E) # 背包(1) → 任务(9)
			_next = _t + 0.25
		11:
			_check(_has_menu_label("—— 任务 ——"), "GameMenu 任务页可打开")
			_check(_has_menu_label("村外除患") and _has_menu_label("采集止血草"), "任务页列出两条已完成任务")
			_check(_has_menu_label("已完成") and _has_menu_label("王村长"), "任务页显示状态、目标与发布人详情")
			_press("right")
		12:
			_release("right")
			_check(_has_menu_label("采药人"), "任务页横向导航切换详情")
			_press("menu")
		13:
			_release("menu")
			return _finish()
		_:
			return _finish()
	_step += 1
	return false
