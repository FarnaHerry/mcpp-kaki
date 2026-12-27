# 鲲鹏遗墟秘境测试（北俱芦洲·高天云墟）：
# ①渡劫+travel 北俱芦洲 ②入口 Portal（target_scene/prompt）③↑ 进入遗墟
# ④房间挂载 + suppressed_realm=9 + NoFlyZone 罡风走廊 + 敌情装配
#   （风雷鸟×2/realm9、鹏灵卫×2/realm9、精英鹏灵卫·迅捷、鲲鹏残灵 Boss realm9 ×5 血）
# ⑤击杀 Boss → 鲲鹏羽掉落（命名表 kun_peng_yi_xu + _on_boss_died 双保险）+ 隐藏极品灵石
# ⑥↑ 出遗墟回北俱入口 & suppressed_realm 还原为 -1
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

func _find_kpyx_portal():
	for p in root.find_children("*", "Portal", true, false):
		if String(p.get("target_scene")).ends_with("kun_peng_yi_xu.tscn"):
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
			# ①渡劫解锁 + travel 北俱芦洲
			_player().call("get_cultivation").call("set_realm", 9)
			var cm = _find("ContinentManager")
			_check(cm != null, "ContinentManager 存在")
			_check(bool(cm.call("travel_to_direct", "beijulu")), "travel 北俱芦洲")
			_next = _t + 1.5
			_step = 1
		1:
			var sc = String(current_scene.scene_file_path)
			_check(sc.ends_with("beijulu.tscn"), "到达北俱芦洲: " + sc)
			# ②入口 Portal
			var portal = _find_kpyx_portal()
			_check(portal != null, "鲲鹏遗墟入口 Portal 存在")
			if portal:
				_check(String(portal.get("prompt_text")) == "[↑] 进入鲲鹏遗墟", "入口提示: " + String(portal.get("prompt_text")))
				_check(abs(portal.position.x - 4050.0) < 1.0, "入口位置 x=%.0f" % portal.position.x)
			_check(_find("Boss_XuanMing") != null, "既有玄冥 Boss 未受影响")
			_player().global_position = Vector2(4050, 210)
			_next = _t + 0.6
			_step = 2
		2:
			# ③↑ 进入鲲鹏遗墟
			Input.action_press("up")
			_next = _t + 0.2
			_step = 3
		3:
			Input.action_release("up")
			_next = _t + 0.8
			_step = 4
		4:
			# ④遗墟挂载 + 压制 + NoFlyZone + 敌情装配
			var room = current_scene.get_node_or_null("KunPengYiXu")
			_check(room != null, "鲲鹏遗墟已挂载")
			_check(_player().get_parent() == room, "玩家已重挂载进遗墟")
			_check(int(_player().get("suppressed_realm")) == 9, "遗墟内修为压制 realm=9（实际=%d）" % int(_player().get("suppressed_realm")))
			if room:
				var nf = room.get_node_or_null("NoFly_GustCorridor")
				_check(nf != null, "罡风走廊 NoFlyZone 存在")
				for i in range(2):
					var fl = room.find_child("FengLeiNiao%d" % i, true, false)
					_check(fl != null and int(fl.call("get_realm")) == 9, "风雷鸟%d 在场 realm9" % i)
					if fl:
						_check(bool(fl.get("is_flying")), "风雷鸟%d is_flying" % i)
				for i in range(2):
					var pw = room.find_child("PengLingWei%d" % i, true, false)
					_check(pw != null and int(pw.call("get_realm")) == 9, "鹏灵卫%d 在场 realm9" % i)
					if pw:
						_check(bool(pw.get("is_ranged")), "鹏灵卫%d is_ranged" % i)
						_check(String(pw.get("proj_element")) == "feng", "鹏灵卫%d proj_element=feng（实际=%s）" % [i, String(pw.get("proj_element"))])
				var elite = room.find_child("PengLingWeiElite", true, false)
				_check(elite != null, "精英鹏灵卫守上层遗台")
				if elite:
					_check(int(elite.get("elite_tier")) == 1, "精英化 tier=1")
					_check(String(elite.get("affix_id")) == "xun_jie", "迅捷词缀 xun_jie")
				var boss = room.find_child("Boss_KunPengCanLing", true, false)
				_check(boss != null, "鲲鹏残灵 Boss 在场")
				if boss:
					_check(bool(boss.get("is_boss")), "鲲鹏残灵 is_boss")
					_check(int(boss.call("get_realm")) == 9, "鲲鹏残灵 realm9")
					_check(abs(float(boss.call("get_max_health")) - 10450.0) < 0.5, "Boss ×5 血量 10450（实际 %.0f）" % float(boss.call("get_max_health")))
			_next = _t + 0.3
			_step = 5
		5:
			# ⑤击杀 Boss → 鲲鹏羽掉落 + 隐藏极品灵石
			var boss = _find("Boss_KunPengCanLing")
			_check(boss != null and float(boss.call("get_current_health")) > 0, "鲲鹏残灵存活待击")
			var p = _player()
			p.call("set_current_health", p.call("get_max_health"))
			if boss:
				boss.call("take_damage", 999999.0, p)
			_next = _t + 0.6
			_step = 6
		6:
			var boss2 = _find("Boss_KunPengCanLing")
			_check(boss2 == null or float(boss2.call("get_current_health")) <= 0, "鲲鹏残灵已被击杀")
			var pk_yu = _find_pickup("kun_peng_yu")
			_check(pk_yu != null, "鲲鹏羽掉落生成（命名表 kun_peng_yi_xu + _on_boss_died）")
			var pk_peak = _find_pickup("spirit_stone_peak")
			_check(pk_peak != null, "隐藏秘藏极品灵石存在")
			# ⑥清场小怪防击退偏离门口，再站到 ExitPortal 中心出遗墟
			var room_now = current_scene.get_node_or_null("KunPengYiXu")
			if room_now:
				for n in ["FengLeiNiao0", "FengLeiNiao1", "PengLingWei0", "PengLingWei1", "PengLingWeiElite"]:
					var mob = room_now.find_child(n, true, false)
					if mob:
						mob.call("take_damage", 999999.0, _player())
			var ep = room_now.get_node_or_null("ExitPortal") if room_now else null
			_player().position = ep.position if ep else Vector2(240, 200)
			_player().velocity = Vector2.ZERO
			_next = _t + 0.35
			_step = 7
		7:
			Input.action_press("up")
			_next = _t + 0.2
			_step = 8
		8:
			Input.action_release("up")
			_next = _t + 0.8
			_step = 9
		9:
			_check(current_scene.get_node_or_null("KunPengYiXu") == null, "鲲鹏遗墟已卸载")
			_check(_player().get_parent() == current_scene, "玩家回到北俱芦洲")
			_check(int(_player().get("suppressed_realm")) == -1, "出遗墟修为压制已还原 -1（实际=%d）" % int(_player().get("suppressed_realm")))
			var pos = _player().global_position
			_check(abs(pos.x - 4050.0) < 40.0, "出遗墟回到入口旁（x=%.0f）" % pos.x)
			if _fail == 0:
				print("[TEST] ALL PASS")
			else:
				print("[TEST] ", _fail, " FAILURES")
			return true
	return false
