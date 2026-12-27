# 盘丝古洞秘境测试（西牛贺洲·灵台方寸山与流沙河之间）：
# ①金丹/元婴 travel 西牛贺洲 ②入口 Portal/地标断言 ③↑ 入洞
# ④房间挂载 + 压制 realm4 + 敌情装配（蜘蛛精×2/毒蝎妖×2/精英狂暴蜘蛛精/盘丝大仙 Boss）
# ⑤灌死 Boss → 碧毒珠掉落（命名表 pan_si_dong + _on_boss_died 双保险）
# ⑥↑ 出洞回 x=2350，压制还原为 -1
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

func _cm():
	return root.find_child("ContinentManager", true, false)

func _room():
	return current_scene.get_node_or_null("PanSiDong")

func _find_portal():
	for c in current_scene.get_children():
		if c.get_class() == "Portal" and String(c.get("target_scene")).ends_with("pan_si_dong.tscn"):
			return c
	return null

func _find_pickup(item_id: String):
	var stack := [current_scene]
	while not stack.is_empty():
		var n = stack.pop_back()
		for c in n.get_children():
			stack.push_back(c)
		if n.get_class() == "ItemPickup" and String(n.get("item_id")) == item_id:
			return n
	return null

func _process(delta) -> bool:
	_t += delta
	if _t < _next:
		return false
	paused = false

	match _step:
		0:
			# ①元婴（realm 4）解锁并 travel 西牛贺洲
			_player().call("get_cultivation").call("set_realm", 4)
			var cm = _cm()
			_check(cm != null, "ContinentManager 存在")
			_check(bool(cm.call("is_unlocked", "xiniuhe")), "元婴解锁西牛贺洲")
			_check(bool(cm.call("travel_to_direct", "xiniuhe")), "travel 西牛贺洲")
			_next = _t + 1.5
			_step = 1
		1:
			var sc = String(current_scene.scene_file_path)
			_check(sc.ends_with("xiniuhe.tscn"), "到达西牛贺洲: " + sc)
			# ②入口 Portal + 地标
			var portal = _find_portal()
			_check(portal != null, "盘丝古洞入口 Portal 存在")
			if portal:
				_check(String(portal.get("prompt_text")) == "[↑] 进入盘丝古洞", "入口提示语正确")
				_check(abs(portal.position.x - 2350.0) < 1.0, "入口位于 x=2350")
				_check(Rect2(portal.get("room_bounds")) == Rect2(0, 0, 480, 270), "房间边界 480x270")
			var landmark := false
			for c in current_scene.get_children():
				if c is Label and String(c.text).contains("盘丝古洞"):
					landmark = true
			_check(landmark, "盘丝古洞地标存在")
			_player().global_position = Vector2(2350, 210)
			_next = _t + 0.5
			_step = 2
		2:
			Input.action_press("up")
			_next = _t + 0.25
			_step = 3
		3:
			Input.action_release("up")
			_next = _t + 0.9
			_step = 4
		4:
			# ④房间挂载 + 压制 realm 4 + 敌情装配
			var room = _room()
			_check(room != null, "盘丝古洞已挂载")
			_check(room != null and _player().get_parent() == room, "玩家已重挂载进洞")
			_check(int(_player().get("suppressed_realm")) == 4,
				"洞内压制 realm=4（实际 %d）" % int(_player().get("suppressed_realm")))
			if room:
				_check(room.get_node_or_null("WebPlat1") != null and room.get_node_or_null("WebPlat2") != null,
					"双层蛛网平台存在")
				var mid_pk = _find_pickup("spirit_stone_mid")
				_check(mid_pk != null, "高台隐藏秘藏中品灵石存在")
				for i in range(2):
					var zz = room.find_child("ZhiZhuJing%d" % i, true, false)
					_check(zz != null and String(zz.get("enemy_id")) == "zhi_zhu_jing" and int(zz.call("get_realm")) == 4,
						"蜘蛛精%d 在场 realm4" % i)
					if zz:
						_check(abs(float(zz.call("get_max_health")) - 270.0) < 0.5,
							"蜘蛛精%d HP=270（实际 %.0f）" % [i, float(zz.call("get_max_health"))])
				for i in range(2):
					var dx = room.find_child("DuXieYao%d" % i, true, false)
					_check(dx != null and String(dx.get("enemy_id")) == "du_xie_yao" and int(dx.call("get_realm")) == 4,
						"毒蝎妖%d 在场 realm4" % i)
					if dx:
						_check(bool(dx.get("is_ranged")), "毒蝎妖%d 远程标志" % i)
						_check(String(dx.get("proj_element")) == "mu",
							"毒蝎妖%d 木系毒弹（实际 %s）" % [i, String(dx.get("proj_element"))])
						_check(abs(float(dx.call("get_max_health")) - 240.0) < 0.5,
							"毒蝎妖%d HP=240（实际 %.0f）" % [i, float(dx.call("get_max_health"))])
				var elite = room.find_child("ZhiZhuJingElite", true, false)
				_check(elite != null and int(elite.get("elite_tier")) == 1, "精英蜘蛛精 elite_tier=1")
				if elite:
					_check(String(elite.get("affix_id")) == "kuang_bao",
						"精英词缀 kuang_bao（实际 %s）" % String(elite.get("affix_id")))
				var boss = room.find_child("Boss_PanSiDaXian", true, false)
				_check(boss != null and String(boss.get("enemy_id")) == "pan_si_da_xian", "盘丝大仙 Boss 在场")
				if boss:
					_check(bool(boss.get("is_boss")), "盘丝大仙 is_boss")
					_check(int(boss.call("get_realm")) == 4, "盘丝大仙 realm=4")
					_check(abs(float(boss.call("get_max_health")) - 2400.0) < 0.5,
						"盘丝大仙 HP=2400（实际 %.0f）" % float(boss.call("get_max_health")))
			_next = _t + 0.3
			_step = 5
		5:
			# ⑤灌死 Boss → 必掉碧毒珠
			var boss = current_scene.find_child("Boss_PanSiDaXian", true, false)
			_check(boss != null and float(boss.call("get_current_health")) > 0, "盘丝大仙存活待击")
			var p = _player()
			p.call("set_current_health", p.call("get_max_health"))
			if boss:
				boss.call("take_damage", 999999.0, p)
			_next = _t + 0.6
			_step = 6
		6:
			var boss2 = current_scene.find_child("Boss_PanSiDaXian", true, false)
			_check(boss2 == null or float(boss2.call("get_current_health")) <= 0, "盘丝大仙已被击杀")
			var drop = _find_pickup("bi_du_zhu")
			_check(drop != null, "碧毒珠掉落实体存在")
			# ⑥清场小怪防击退偏离门口，再站到 ExitPortal 中心出洞
			var room_now = _room()
			if room_now:
				for n in ["ZhiZhuJing0", "ZhiZhuJing1", "DuXieYao0", "DuXieYao1", "ZhiZhuJingElite"]:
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
			_next = _t + 0.25
			_step = 8
		8:
			Input.action_release("up")
			_next = _t + 0.9
			_step = 9
		9:
			_check(_room() == null, "盘丝古洞已卸载")
			_check(_player().get_parent() == current_scene, "玩家回到西牛贺洲")
			var pos = _player().global_position
			_check(abs(pos.x - 2350.0) < 40.0, "出洞回到入口位置 (x=%.0f)" % pos.x)
			_check(int(_player().get("suppressed_realm")) == -1,
				"出洞压制还原为 -1（实际 %d）" % int(_player().get("suppressed_realm")))
			if _fail == 0:
				print("[TEST] ALL PASS")
			else:
				print("[TEST] ", _fail, " FAILURES")
			return true
	return false
