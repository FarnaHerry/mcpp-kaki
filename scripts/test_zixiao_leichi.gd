# 紫霄雷池秘境端到端测试（天界·凌霄殿外 x=2280，realm 11 金仙终局秘境）：
# ①金仙 travel 天界 + 天庭街市 Quest_doushuai_alchemy NPC 校验
# ②紫霄雷池入口 Portal / 地标 / 边界断言
# ③↑ 入紫霄雷池 ④房间挂载 + 视差背景 leichi + 压制 realm=11 + NoFly_ThunderPool + 雷池×2 + 导雷玉阶×2
# ⑤敌情断言（雷灵战偶×2 heavy、紫电仙卫×2 远程 proj_element=lei、精英狂暴雷灵战偶、九天雷尊 Boss x=432）
# ⑥高台隐藏极品灵石×2 + 雷池禁飞与雷元素 DoT 扣血
# ⑦击杀九天雷尊掉落首把天品武器「紫霄神雷剑」（grade=3, type=3, slot=0, atk=68, 雷抗 idx6=0.25）
# ⑧清场小怪并归零玩家速度后 ↑ 出池，验证房间卸载、回到 x=2280 且 suppressed_realm 还原为 -1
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
	return current_scene.get_node_or_null("ZixiaoLeichi")


func _find_pickup(room: Node, item_id: String):
	if room == null:
		return null
	for c in room.find_children("*", "Node2D", true, false):
		if c.get_class() == "ItemPickup" and String(c.get("item_id")) == item_id:
			return c
	return null


func _clear_trash_mobs(room: Node):
	if room == null:
		return
	for n in ["ZiDianXianWei0", "ZiDianXianWei1", "LeiLingZhanOu0", "LeiLingZhanOu1", "LeiLingZhanOuElite"]:
		var mob = room.find_child(n, true, false)
		if mob and float(mob.call("get_current_health")) > 0.0:
			mob.call("take_damage", 999999.0, _player())


func _process(delta) -> bool:
	_t += delta
	if _t < _next:
		return false
	paused = false

	match _step:
		0:
			# ①金仙（realm 11）解锁并前往天界
			_player().call("get_cultivation").call("set_realm", 11)
			_check(bool(_cm().call("travel_to_direct", "tianjie")), "travel 天界")
			_next = _t + 1.5
			_step = 1
		1:
			var sc = String(current_scene.scene_file_path)
			_check(sc.ends_with("tianjie.tscn"), "到达天界: " + sc)
			# 天庭街市任务 NPC doushuai_alchemy
			var qnpc = current_scene.get_node_or_null("Quest_doushuai_alchemy")
			_check(qnpc != null and abs(qnpc.position.x - 1355.0) < 1.0, "天庭街市 Quest_doushuai_alchemy NPC 在位 (x=1355)")
			# ②紫霄雷池入口 Portal + 地标断言
			var portal: Node = null
			for c in current_scene.get_children():
				if c.get_class() == "Portal" and String(c.get("target_scene")).ends_with("zixiao_leichi.tscn"):
					portal = c
			_check(portal != null, "紫霄雷池入口 Portal 存在")
			if portal:
				_check(String(portal.get("prompt_text")) == "[↑] 进入紫霄雷池", "入口提示语正确: " + String(portal.get("prompt_text")))
				_check(abs(portal.position.x - 2280.0) < 1.0, "入口位于凌霄殿外 x=2280")
				_check(Rect2(portal.get("room_bounds")) == Rect2(0, 0, 480, 270), "房间边界 480x270")
			var landmark := false
			for c in current_scene.get_children():
				if c is Label and String(c.text).contains("紫霄雷池"):
					landmark = true
			_check(landmark, "紫霄雷池地标存在")
			_check(current_scene.find_child("Boss_JuLingShen", true, false) != null, "既有巨灵神 Boss 未受影响")
			_player().global_position = Vector2(2280, 210)
			_player().velocity = Vector2.ZERO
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
			# ③房间挂载 + 背景路由 + 压制 + NoFlyZone + 雷池 + 敌情断言
			var room = _room()
			_check(room != null, "紫霄雷池已挂载")
			_check(room != null and _player().get_parent() == room, "玩家已重挂载进紫霄雷池")
			_check(int(_player().get("suppressed_realm")) == 11, "秘境压制修为 realm=11")
			if room:
				var bg = room.get_node_or_null("WorldBackground")
				_check(bg != null and String(bg.get_meta("style")) == "leichi", "紫霄雷池远景路由 style=leichi")
				var nf = room.get_node_or_null("NoFly_ThunderPool")
				_check(nf != null, "雷霆重压禁飞区 NoFly_ThunderPool 存在")
				var pools := 0
				for i in range(2):
					var tp = room.get_node_or_null("ThunderPool%d" % i)
					if tp != null and tp.is_in_group("thunder_pools"):
						pools += 1
				_check(pools == 2, "紫霄雷池电浆区 x%d（应2）" % pools)
				_check(room.get_node_or_null("JadeConductorL") != null and room.get_node_or_null("JadeConductorR") != null,
					"悬空导雷玉阶左右踏台存在")
				for i in range(2):
					var zd = room.find_child("ZiDianXianWei%d" % i, true, false)
					_check(zd != null and String(zd.get("enemy_id")) == "zi_dian_xian_wei" and int(zd.get("realm")) == 11,
						"紫电仙卫%d 在场 realm=11" % i)
					_check(zd != null and bool(zd.get("is_ranged")) and String(zd.get("proj_element")) == "lei",
						"紫电仙卫%d 远程雷弹 proj_element=lei" % i)
				for i in range(2):
					var ll = room.find_child("LeiLingZhanOu%d" % i, true, false)
					_check(ll != null and String(ll.get("enemy_id")) == "lei_ling_zhan_ou" and int(ll.get("realm")) == 11,
						"雷灵战偶%d 在场 realm=11" % i)
					_check(ll != null and float(ll.call("get_defense")) >= 5.0, "雷灵战偶%d heavy 重甲加成生效" % i)
				var elite = room.find_child("LeiLingZhanOuElite", true, false)
				_check(elite != null and String(elite.get("enemy_id")) == "lei_ling_zhan_ou" and int(elite.get("elite_tier")) == 1,
					"精英雷灵战偶在场 elite_tier=1")
				_check(elite != null and String(elite.get("affix_id")) == "kuang_bao", "精英雷灵战偶词缀=kuang_bao")
				var boss = room.find_child("Boss_JiuTianLeiZun", true, false)
				_check(boss != null and String(boss.get("enemy_id")) == "jiu_tian_lei_zun", "九天雷尊 Boss 在场")
				if boss:
					_check(bool(boss.get("is_boss")), "九天雷尊 is_boss")
					_check(int(boss.get("realm")) == 11, "九天雷尊 realm=11")
					_check(String(boss.call("get_drop_table")) == "zixiao_leichi", "九天雷尊掉落表=zixiao_leichi")
					_check(boss.position.x > 300.0 and boss.position.x <= 460.0,
						"九天雷尊位于雷池东殿区间 (x=%.0f)" % boss.position.x)
					_check(abs(float(boss.call("get_max_health")) - 16250.0) < 0.5,
						"九天雷尊 Boss ×5 血量 16250（实际 %.0f）" % float(boss.call("get_max_health")))
				var peak_pk = _find_pickup(room, "spirit_stone_peak")
				_check(peak_pk != null and int(peak_pk.get("quantity")) == 2, "高台隐藏极品灵石×2 存在")
				# 清场小怪（防后续测试与出池门口被击退干扰）
				_clear_trash_mobs(room)
			_next = _t + 0.45
			_step = 5
		5:
			# ⑥踏入西侧雷池：验证 NoFly_ThunderPool 禁飞 + 雷池雷元素 DoT 扣血
			var p = _player()
			p.call("set_current_health", p.call("get_max_health"))
			p.velocity = Vector2.ZERO
			p.position = Vector2(140, 236)
			_next = _t + 1.1
			_step = 6
		6:
			var p = _player()
			_check(bool(p.call("is_flight_blocked")), "雷霆重压区 NoFly_ThunderPool 禁飞生效")
			_check(float(p.call("get_current_health")) < float(p.call("get_max_health")),
				"紫霄雷池电浆 DoT 扣血生效 (%.0f/%.0f)" % [p.call("get_current_health"), p.call("get_max_health")])
			# 回到中央安全台并击杀九天雷尊
			p.position = Vector2(240, 206)
			p.velocity = Vector2.ZERO
			p.call("set_current_health", p.call("get_max_health"))
			var boss = current_scene.find_child("Boss_JiuTianLeiZun", true, false)
			_check(boss != null and float(boss.call("get_current_health")) > 0.0, "九天雷尊存活待击")
			if boss:
				boss.call("take_damage", 999999.0, p)
			_next = _t + 0.7
			_step = 7
		7:
			var boss = current_scene.find_child("Boss_JiuTianLeiZun", true, false)
			_check(boss == null or float(boss.call("get_current_health")) <= 0.0, "九天雷尊已被击杀")
			var room = _room()
			_check(_find_pickup(room, "zi_xiao_shen_lei_jian") != null, "天品武器紫霄神雷剑掉落实体存在")
			_check(_find_pickup(room, "spirit_stone_peak") != null, "极品灵石掉落实体存在")
			var idb = current_scene.find_child("ItemDatabase", true, false)
			if idb and bool(idb.call("has_item", "zi_xiao_shen_lei_jian")):
				var info: Dictionary = idb.call("get_item_info", "zi_xiao_shen_lei_jian")
				var er: Array = info.get("elem_resist", [])
				_check(int(info.get("grade", -1)) == 3 and int(info.get("type", -1)) == 3 and int(info.get("equip_slot", -1)) == 0,
					"紫霄神雷剑品级=3(天品) 类型=3(装备) 槽位=0(武器)")
				_check(is_equal_approx(float(info.get("attack_bonus", 0.0)), 68.0) and er.size() > 6 and is_equal_approx(float(er[6]), 0.25),
					"紫霄神雷剑 攻击+68 雷抗(idx6)+25%")
			# ⑧确保剩余小怪全清、玩家速度归零后对准 ExitPortal 离开
			_clear_trash_mobs(room)
			var ep = room.get_node_or_null("ExitPortal") if room else null
			_player().velocity = Vector2.ZERO
			_player().position = ep.position if ep else Vector2(240, 220)
			_player().velocity = Vector2.ZERO
			_next = _t + 0.4
			_step = 8
		8:
			_player().velocity = Vector2.ZERO
			Input.action_press("up")
			_next = _t + 0.25
			_step = 9
		9:
			Input.action_release("up")
			_next = _t + 0.9
			_step = 10
		10:
			_check(_room() == null, "紫霄雷池已卸载")
			_check(_player().get_parent() == current_scene, "玩家回到天界")
			_check(int(_player().get("suppressed_realm")) == -1, "出池压制修为已还原为 -1")
			_check(not bool(_player().call("is_flight_blocked")), "出池禁飞状态已解除")
			var pos = _player().global_position
			_check(abs(pos.x - 2280.0) < 40.0, "出池回到入口位置 (x=%.0f)" % pos.x)
			if _fail == 0:
				print("[TEST] ALL PASS")
			else:
				print("[TEST] ", _fail, " FAILURES")
			return true
	return false
