# 兜率火府秘境测试（天界·兜率宫丹炉旁 x=2740，realm 10）：
# ①真仙 travel 天界 ②入口 Portal/地标断言 ③↑ 入兜率火府 ④玩家重挂载 + 压制 realm=10
# ⑤岩浆 FireZone×2 + 敌情断言（火灵童子×2 远程、铜炉卫×2、精英厚甲铜炉卫、太清炉灵 Boss x=432）
# ⑥隐藏极品灵石 ⑦岩浆 dot 扣血 ⑧击杀 Boss 掉落九转金丹 + 太清火莲 ⑨↑ 出府还原 suppressed_realm=-1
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
	return current_scene.get_node_or_null("DoushuaiHuofu")

func _find_pickup(room: Node, item_id: String):
	if room == null:
		return null
	for c in room.find_children("*", "Node2D", true, false):
		if c.get_class() == "ItemPickup" and String(c.get("item_id")) == item_id:
			return c
	return null

func _process(delta) -> bool:
	_t += delta
	if _t < _next:
		return false
	paused = false

	match _step:
		0:
			# ①真仙（realm 10）解锁并前往天界
			_player().call("get_cultivation").call("set_realm", 10)
			_check(_cm().call("travel_to_direct", "tianjie"), "travel 天界")
			_next = _t + 1.5
			_step = 1
		1:
			var sc = String(current_scene.scene_file_path)
			_check(sc.ends_with("tianjie.tscn"), "到达天界: " + sc)
			# ②入口 Portal + 地标断言
			var portal: Node = null
			for c in current_scene.get_children():
				if c.get_class() == "Portal" and String(c.get("prompt_text")).contains("兜率火府"):
					portal = c
			_check(portal != null, "兜率火府入口 Portal 存在")
			if portal:
				_check(String(portal.get("prompt_text")) == "[↑] 进入兜率火府", "入口提示语正确")
				_check(abs(portal.position.x - 2740.0) < 1.0, "入口位于丹炉旁 x=2740")
				_check(Rect2(portal.get("room_bounds")) == Rect2(0, 0, 480, 270), "房间边界 480x270")
			var landmark := false
			for c in current_scene.get_children():
				if c is Label and String(c.text).contains("兜率火府"):
					landmark = true
			_check(landmark, "兜率火府地标存在")
			_player().global_position = Vector2(2740, 210)
			_next = _t + 0.5
			_step = 2
		2:
			Input.action_press("up")
			_next = _t + 0.3
			_step = 3
		3:
			Input.action_release("up")
			_next = _t + 1.0
			_step = 4
		4:
			# ③房间挂载 + 压制 + FireZone + 敌情断言
			var room = _room()
			_check(room != null, "兜率火府已挂载")
			_check(room != null and _player().get_parent() == room, "玩家已重挂载进府")
			_check(int(_player().get("suppressed_realm")) == 10, "秘境压制修为 realm=10")
			if room:
				var pools := 0
				for i in range(2):
					var fz = room.get_node_or_null("MagmaPool%d" % i)
					if fz != null and fz.is_in_group("fire_zones"):
						pools += 1
				_check(pools == 2, "丹火岩浆池 FireZone x%d（应2）" % pools)
				for i in range(2):
					var hl = room.find_child("HuoLingTongZi%d" % i, true, false)
					_check(hl != null and String(hl.get("enemy_id")) == "huo_ling_tong_zi" and int(hl.get("realm")) == 10,
						"火灵童子%d 在场 realm=10" % i)
					_check(hl != null and bool(hl.get("is_ranged")), "火灵童子%d 远程" % i)
				for i in range(2):
					var tl = room.find_child("TongLuWei%d" % i, true, false)
					_check(tl != null and String(tl.get("enemy_id")) == "tong_lu_wei" and int(tl.get("realm")) == 10,
						"铜炉卫%d 在场 realm=10" % i)
				var elite = room.find_child("TongLuWeiElite", true, false)
				_check(elite != null and String(elite.get("enemy_id")) == "tong_lu_wei" and int(elite.get("elite_tier")) == 1,
					"精英铜炉卫在场 elite_tier=1")
				_check(elite != null and String(elite.get("affix_id")) == "hou_jia", "精英铜炉卫词缀=hou_jia")
				var boss = room.find_child("Boss_TaiQingLuLing", true, false)
				_check(boss != null and String(boss.get("enemy_id")) == "tai_qing_lu_ling", "太清炉灵 Boss 在场")
				if boss:
					_check(bool(boss.get("is_boss")), "太清炉灵 is_boss")
					_check(int(boss.get("realm")) == 10, "太清炉灵 realm=10")
					_check(String(boss.call("get_drop_table")) == "doushuai_huofu", "太清炉灵掉落表=doushuai_huofu")
					_check(boss.position.x > 300.0 and boss.position.x <= 460.0, "太清炉灵位于火府东殿区间")
				_check(_find_pickup(room, "spirit_stone_peak") != null, "藏丹高台极品灵石存在")
			# 清场小怪（防岩浆 dot 测试期间被围殴）
			for n in ["HuoLingTongZi0", "HuoLingTongZi1", "TongLuWei0", "TongLuWei1", "TongLuWeiElite"]:
				var e = current_scene.find_child(n, true, false)
				if e:
					e.call("take_damage", 999999.0, _player())
			_next = _t + 0.5
			_step = 5
		5:
			# ⑤岩浆 dot 扣血
			var p = _player()
			p.call("set_current_health", p.call("get_max_health"))
			p.position = Vector2(140, 240)
			_next = _t + 1.2
			_step = 6
		6:
			var p = _player()
			_check(float(p.call("get_current_health")) < float(p.call("get_max_health")),
				"丹火岩浆 dot 扣血 (%.0f/%.0f)" % [p.call("get_current_health"), p.call("get_max_health")])
			p.position = Vector2(240, 210)
			p.call("set_current_health", p.call("get_max_health"))
			var boss = current_scene.find_child("Boss_TaiQingLuLing", true, false)
			_check(boss != null and float(boss.call("get_current_health")) > 0, "太清炉灵存活待击")
			if boss:
				boss.call("take_damage", 999999.0, p)
			_next = _t + 0.8
			_step = 7
		7:
			var boss = current_scene.find_child("Boss_TaiQingLuLing", true, false)
			_check(boss == null or float(boss.call("get_current_health")) <= 0, "太清炉灵已被击杀")
			var room = _room()
			_check(_find_pickup(room, "jiu_zhuan_jin_dan") != null, "九转金丹掉落实体存在")
			_check(_find_pickup(room, "tai_qing_huo_lian") != null, "太清火莲掉落实体存在")
			# ⑨出府（ExitPortal 在 480×270 底中 x=240, y=220）
			_player().position = Vector2(240, 220)
			_next = _t + 0.5
			_step = 8
		8:
			Input.action_press("up")
			_next = _t + 0.3
			_step = 9
		9:
			Input.action_release("up")
			_next = _t + 1.0
			_step = 10
		10:
			_check(_room() == null, "兜率火府已卸载")
			_check(_player().get_parent() == current_scene, "玩家回到天界")
			_check(int(_player().get("suppressed_realm")) == -1, "出府压制修为已还原为 -1")
			var pos = _player().global_position
			_check(abs(pos.x - 2740.0) < 40.0, "出府回到入口位置 (x=%.0f)" % pos.x)
			if _fail == 0:
				print("[TEST] ALL PASS")
			else:
				print("[TEST] ", _fail, " FAILURES")
			return true
	return false
