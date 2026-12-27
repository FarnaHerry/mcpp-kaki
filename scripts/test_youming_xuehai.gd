# 幽冥血海 & 阿修罗血殿 端到端测试：
# ①地府黄泉路血海门存在且既有点位完整 ②沉入幽冥血海（travel_to_direct 或血海门 ↑）
# ③鬼市驿站安全区 + 2 NPC + 敌群/危害区域 ④阿修罗血殿 Portal ↑ 入殿
# ⑤敌情装配（血煞鬼×2/血鸦蝠×1/精英修罗战将 kuang_bao/血海修罗王 Boss）+ 压制 realm 8
# ⑥击杀 Boss → 血煞珠 xue_sha_zhu + 极品灵石掉落 ⑦↑ 出殿回血海入口 + 压制还原 -1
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

func _check(cond: bool, msg: String):
	if cond:
		print("[PASS] ", msg)
	else:
		_fail += 1
		print("[FAIL] ", msg)

func _player():
	return root.find_child("Player", true, false)

func _find(s: String):
	return root.find_child(s, true, false)

func _find_xuedian_portal():
	for p in root.find_children("*", "Portal", true, false):
		if String(p.get("target_scene")).ends_with("xiuluo_xuedian.tscn"):
			return p
	return null

func _find_pickup(item_id: String):
	var stack := [current_scene]
	while not stack.is_empty():
		var n = stack.pop_back()
		for c in n.get_children():
			stack.push_back(c)
		var v = n.get("item_id")
		if (typeof(v) == TYPE_STRING_NAME or typeof(v) == TYPE_STRING) and String(v) == item_id:
			return n
	return null

func _process(delta) -> bool:
	_t += delta
	if _t < _next:
		return false
	paused = false

	match _step:
		0:
			# ① 大乘境（realm 8）→ 进地府验证血海门
			_player().call("get_cultivation").call("set_realm", 8)
			var gm = _find("GameManager")
			_check(gm != null, "GameManager 存在")
			gm.call("enter_difu")
			_next = _t + 1.5
			_step = 1
		1:
			var sc = String(current_scene.scene_file_path)
			_check(sc.ends_with("difu.tscn"), "到达地府: " + sc)
			_check(_find("Panguan") != null and _find("QinGuangWang") != null and _find("ShengSiBo") != null and _find("HuanYangGate") != null, "地府既有设施完好")
			var xg = _find("XueHaiGate")
			_check(xg != null, "地府西端血海门 XueHaiGate 存在")
			if xg:
				_check(abs(xg.position.x - 75.0) < 5.0, "血海门位置 x≈75（实际 %.0f）" % xg.position.x)
			_player().position = Vector2(75, 200)
			_next = _t + 0.6
			_step = 2
		2:
			# ② ↑ 沉入幽冥血海
			Input.action_press("up")
			_next = _t + 0.2
			_step = 3
		3:
			Input.action_release("up")
			_next = _t + 1.5
			_step = 4
		4:
			# ③ 幽冥血海大陆验证
			var sc = String(current_scene.scene_file_path)
			_check(sc.ends_with("youming_xuehai.tscn"), "沉入幽冥血海: " + sc)
			_check(_find("SafeZone_鬼市驿站") != null, "鬼市驿站安全区存在")
			_check(_find("TownNpc_鬼市牙人") != null, "鬼市牙人 NPC 存在")
			_check(_find("TownNpc_孟婆茶摊") != null, "孟婆茶摊 NPC 存在")
			_check(_find("ReturnDifuGate") != null, "重返黄泉路门存在")
			_check(_find("BloodPool_430") != null, "血煞沸池 Hazard 存在")
			_check(_find("WeakBlood_2090") != null, "弱血禁飞区存在")
			_check(_find("XueShaGui0") != null and _find("XueYaFu0") != null and _find("XiuLuoZhanJiang0") != null, "血海敌群已生成")
			var portal = _find_xuedian_portal()
			_check(portal != null, "阿修罗血殿入口 Portal 存在")
			if portal:
				_check(String(portal.get("prompt_text")) == "[↑] 进入阿修罗血殿", "入口提示: " + String(portal.get("prompt_text")))
			_player().global_position = Vector2(2440, 210)
			_next = _t + 0.6
			_step = 5
		5:
			# ④ ↑ 入阿修罗血殿
			Input.action_press("up")
			_next = _t + 0.2
			_step = 6
		6:
			Input.action_release("up")
			_next = _t + 0.8
			_step = 7
		7:
			# ⑤ 秘境装配 + 压制 realm 8 + 敌情校验
			var room = current_scene.get_node_or_null("XiuLuoXueDian")
			_check(room != null, "阿修罗血殿已挂载")
			_check(_player().get_parent() == room, "玩家已重挂载进血殿")
			_check(int(_player().get("suppressed_realm")) == 8, "血殿内修为压制 realm 8")
			if room:
				_check(room.find_child("NoFly_WeakBlood", true, false) != null, "弱血渡槽 NoFlyZone 存在")
				for i in range(2):
					var g = room.find_child("XueShaGui%d" % i, true, false)
					_check(g != null and int(g.call("get_realm")) == 8, "血煞鬼%d 在场 realm8" % i)
				var bat = room.find_child("XueYaFu0", true, false)
				_check(bat != null and int(bat.call("get_realm")) == 8, "血鸦蝠在场 realm8")
				var elite = room.find_child("XiuLuoZhanJiangElite", true, false)
				_check(elite != null and int(elite.get("elite_tier")) == 1, "精英修罗战将守殿 tier=1")
				if elite:
					_check(String(elite.get("affix_id")) == "kuang_bao", "精英词缀 kuang_bao")
				var boss = room.find_child("Boss_XueHaiXiuLuoWang", true, false)
				_check(boss != null, "血海修罗王 Boss 在场")
				if boss:
					_check(bool(boss.get("is_boss")), "血海修罗王 is_boss")
					_check(int(boss.call("get_realm")) == 8, "血海修罗王 realm8")
					_check(abs(float(boss.call("get_max_health")) - 8000.0) < 0.5, "Boss ×5×5 血量 8000（实际 %.0f）" % float(boss.call("get_max_health")))
			_next = _t + 0.3
			_step = 8
		8:
			# ⑥ 击杀 Boss → 血煞珠 + 极品灵石掉落
			var boss = _find("Boss_XueHaiXiuLuoWang")
			_check(boss != null and float(boss.call("get_current_health")) > 0, "血海修罗王存活待击")
			var p = _player()
			p.call("set_current_health", p.call("get_max_health"))
			if boss:
				boss.call("take_damage", 999999.0, p)
			_next = _t + 0.6
			_step = 9
		9:
			var boss2 = _find("Boss_XueHaiXiuLuoWang")
			_check(boss2 == null or float(boss2.call("get_current_health")) <= 0, "血海修罗王已被击杀")
			_check(_find_pickup("xue_sha_zhu") != null, "血煞珠掉落生成")
			_check(_find_pickup("spirit_stone_peak") != null, "极品灵石掉落/秘藏存在")
			# ⑦ 出殿（ExitPortal 在 240, 220）
			_player().position = Vector2(240, 200)
			_next = _t + 0.6
			_step = 10
		10:
			Input.action_press("up")
			_next = _t + 0.2
			_step = 11
		11:
			Input.action_release("up")
			_next = _t + 0.8
			_step = 12
		12:
			_check(current_scene.get_node_or_null("XiuLuoXueDian") == null, "阿修罗血殿已卸载")
			_check(_player().get_parent() == current_scene, "玩家回到幽冥血海")
			_check(int(_player().get("suppressed_realm")) == -1, "出殿修为压制已还原 -1")
			var pos = _player().global_position
			_check(abs(pos.x - 2440.0) < 40.0, "出殿回到血殿入口旁（x=%.0f）" % pos.x)
			if _fail == 0:
				print("[TEST] ALL PASS")
			else:
				print("[TEST] ", _fail, " FAILURES")
			return true
	return false
