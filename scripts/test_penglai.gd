# 蓬莱仙岛 & 归墟海眼 端到端测试：
# ①东胜神洲东海尽头 PenglaiGate（x=8900）存在、与龙宫/尽头墙不重叠，且低境界（realm<5）拒绝进入
# ②化神境（realm 5）↑ 乘风赴蓬莱 → penglai.tscn
# ③迎仙坊安全区 + 商店掌柜 + 2 城镇 NPC + 任务 NPC（penglai_immortal_dew）+ 灵草/浮空云屿秘藏/敌群
# ④归墟海眼 Portal（x=2420）↑ 进入秘境 → 修为压制 realm 5 + 旋涡水道 NoFlyZone 禁飞
# ⑤敌情校验（碧海鲛人×2、玄甲海卫×2、精英·厚甲玄甲海卫、归墟玄龟 Boss x=432）+ 高礁千年珍珠
# ⑥击杀归墟玄龟 Boss → 必掉归墟玄甲 gui_xu_xuan_jia + 蓬莱仙露 peng_lai_xian_lu
# ⑦↑ 出归墟海眼回蓬莱（压制还原 -1）+ 西端 ReturnDongshengGate ↑ 乘风返东海
extends SceneTree

var _t := 0.0
var _next := 1.0
var _step := 0
var _fail := 0
var _boss_spawn_x := -1.0

func _initialize():
	# 进房后 Boss 会立即追击，在入树时记录出生点。
	node_added.connect(func(node: Node):
		if node.name == "Boss_GuiXuXuanGui":
			_boss_spawn_x = node.position.x
	)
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

func _find_guixu_portal():
	for p in root.find_children("*", "Portal", true, false):
		if String(p.get("target_scene")).ends_with("guixu_haiyan.tscn"):
			return p
	return null

func _find_pickup(item_id: String, qty_min := 1):
	var stack := [current_scene]
	while not stack.is_empty():
		var n = stack.pop_back()
		for c in n.get_children():
			stack.push_back(c)
		var v = n.get("item_id")
		if (typeof(v) == TYPE_STRING_NAME or typeof(v) == TYPE_STRING) and String(v) == item_id:
			var q = int(n.get("quantity"))
			if q >= qty_min:
				return n
	return null

func _count_herbs(herb_id: String) -> int:
	var cnt := 0
	for c in current_scene.get_children():
		if c.has_method("get_herb_id") and String(c.call("get_herb_id")) == herb_id:
			cnt += 1
	return cnt

func _process(delta) -> bool:
	_t += delta
	if _t < _next:
		return false
	paused = false

	match _step:
		0:
			# ① 东海之滨 PenglaiGate 检查 + 低境界门槛拦截测试
			var pg = _find("PenglaiGate")
			_check(pg != null, "东海之滨 PenglaiGate 存在")
			if pg:
				_check(abs(pg.position.x - 8900.0) < 5.0, "PenglaiGate 位于 x≈8900（实际 %.0f，不与龙宫 8600 重叠）" % pg.position.x)
			_check(_find("Wall_9000_40") != null, "东海尽头墙 Wall_9000_40 完好")
			# 设金丹（realm 3 < 5），尝试触发应被拦截
			_player().call("get_cultivation").call("set_realm", 3)
			_player().global_position = Vector2(8900, 210)
			_next = _t + 0.5
			_step = 1
		1:
			Input.action_press("up")
			_next = _t + 0.2
			_step = 2
		2:
			Input.action_release("up")
			_next = _t + 0.5
			_step = 3
		3:
			var sc0 = String(current_scene.scene_file_path)
			_check(sc0.ends_with("main.tscn"), "金丹境（realm<5）被海雾拦截，留在 main.tscn")
			# ② 升至化神境（realm 5），按 ↑ 乘风赴蓬莱
			_player().call("get_cultivation").call("set_realm", 5)
			_next = _t + 0.2
			_step = 4
		4:
			Input.action_press("up")
			_next = _t + 0.2
			_step = 5
		5:
			Input.action_release("up")
			_next = _t + 1.5
			_step = 6
		6:
			# ③ 蓬莱仙岛内容装配校验
			var sc = String(current_scene.scene_file_path)
			_check(sc.ends_with("penglai.tscn"), "抵达蓬莱仙岛: " + sc)
			# 提升到合体境（realm 7），以便验证归墟海眼压制 realm 5
			_player().call("get_cultivation").call("set_realm", 7)
			_check(_find("ReturnDongshengGate") != null, "西端返东海仙渡门 ReturnDongshengGate 存在")
			_check(_find("SafeZone_迎仙坊") != null, "迎仙坊安全区存在")
			_check(_find("ShopKeeper") != null, "迎仙坊商店掌柜存在")
			_check(_find("TownNpc_蓬莱散仙") != null, "迎仙坊 NPC 蓬莱散仙存在")
			_check(_find("TownNpc_海云茶肆") != null, "迎仙坊 NPC 海云茶肆存在")
			var qnpc = _find("Quest_penglai_immortal_dew")
			_check(qnpc != null, "迎仙坊任务 NPC Quest_penglai_immortal_dew 存在")
			if qnpc:
				_check(String(qnpc.get("quest_id")) == "penglai_immortal_dew", "任务 NPC quest_id == penglai_immortal_dew")
				_check(abs(qnpc.position.x - 1335.0) < 2.0, "任务 NPC 位于 (1335, 210)")
			# 蓬莱敌群 + 灵草 + 浮空云屿秘藏
			var crane = _find("XianHeYao0")
			var mermaid = _find("BiHaiJiaoRen0")
			var guard = _find("XuanJiaHaiWei0")
			_check(crane != null and bool(crane.get("is_flying")) and int(crane.call("get_realm")) == 5, "仙鹤妖飞行怪在场 realm 5")
			_check(mermaid != null and bool(mermaid.get("is_ranged")) and String(mermaid.get("proj_element")) == "shui", "碧海鲛人远程水弹在场")
			_check(guard != null and int(guard.call("get_realm")) == 5, "玄甲海卫在场 realm 5")
			_check(_count_herbs("bing_xin_lian") >= 1 and _count_herbs("wu_dao_cha") >= 1 and _count_herbs("qian_nian_ling_zhi") >= 1,
				"蓬莱三类灵草（冰心莲/悟道茶/千年灵芝）齐全")
			_check(_find_pickup("spirit_stone_high", 2) != null, "浮空云屿隐藏秘藏上品灵石×2 存在")
			var portal = _find_guixu_portal()
			_check(portal != null, "归墟海眼入口 Portal 存在")
			if portal:
				_check(abs(portal.position.x - 2420.0) < 2.0, "归墟海眼 Portal 位于 x=2420")
				_check(String(portal.get("prompt_text")) == "[↑] 进入归墟海眼", "归墟海眼入口提示正确")
			_player().global_position = Vector2(2420, 210)
			_next = _t + 0.6
			_step = 7
		7:
			# ④ ↑ 进入归墟海眼
			Input.action_press("up")
			_next = _t + 0.2
			_step = 8
		8:
			Input.action_release("up")
			_next = _t + 0.8
			_step = 9
		9:
			# ⑤ 归墟海眼秘境装配 + 压制 realm 5 + 旋涡禁飞 + 敌情与秘藏
			var room = current_scene.get_node_or_null("GuiXuHaiYan")
			_check(room != null, "归墟海眼已挂载")
			_check(_player().get_parent() == room, "玩家已重挂载进归墟海眼")
			_check(int(_player().get("suppressed_realm")) == 5, "归墟海眼内修为压制 realm 5")
			# 入口 (48, 200) 位于海眼旋涡水道 NoFlyZone 内 → 禁飞
			_check(bool(_player().call("is_flight_blocked")) and not bool(_player().call("can_fly")), "海眼旋涡水道禁飞生效")
			if room:
				_check(room.find_child("NoFly_SeaEyeVortex", true, false) != null, "NoFly_SeaEyeVortex 节点存在")
				for i in range(2):
					var jr = room.find_child("BiHaiJiaoRen%d" % i, true, false)
					_check(jr != null and int(jr.call("get_realm")) == 5 and bool(jr.get("is_ranged")), "秘境碧海鲛人%d 在场 realm 5" % i)
				for i in range(2):
					var hw = room.find_child("XuanJiaHaiWei%d" % i, true, false)
					_check(hw != null and int(hw.call("get_realm")) == 5, "秘境玄甲海卫%d 在场 realm 5" % i)
				var elite = room.find_child("XuanJiaHaiWeiElite", true, false)
				_check(elite != null and int(elite.get("elite_tier")) == 1 and String(elite.get("affix_id")) == "hou_jia",
					"精英玄甲海卫（厚甲 hou_jia）守台")
				var boss = room.find_child("Boss_GuiXuXuanGui", true, false)
				_check(boss != null, "归墟玄龟 Boss 在场")
				if boss:
					_check(bool(boss.get("is_boss")), "归墟玄龟 is_boss == true")
					_check(int(boss.call("get_realm")) == 5, "归墟玄龟 realm == 5")
					_check(abs(_boss_spawn_x - 432.0) < 2.0, "归墟玄龟出生于 x=432")
					_check(abs(float(boss.call("get_max_health")) - 3500.0) < 1.0,
						"归墟玄龟 ×5 血量 3500（实际 %.0f）" % float(boss.call("get_max_health")))
			_check(_find_pickup("qian_nian_zhen_zhu") != null, "高礁隐藏千年珍珠秘藏存在")
			# 走出旋涡水道（x=200）验证恢复飞行
			_player().position = Vector2(200, 140)
			_next = _t + 0.5
			_step = 10
		10:
			_check(not bool(_player().call("is_flight_blocked")) and bool(_player().call("can_fly")), "离开旋涡水道恢复飞行")
			# ⑥ 击杀归墟玄龟 Boss → 验证双必掉（归墟玄甲 + 蓬莱仙露）
			var boss = _find("Boss_GuiXuXuanGui")
			_check(boss != null and float(boss.call("get_current_health")) > 0, "归墟玄龟存活待击")
			var p = _player()
			p.call("set_current_health", p.call("get_max_health"))
			if boss:
				boss.call("take_damage", 999999.0, p)
			_next = _t + 0.6
			_step = 11
		11:
			var boss2 = _find("Boss_GuiXuXuanGui")
			_check(boss2 == null or float(boss2.call("get_current_health")) <= 0, "归墟玄龟已被击杀")
			_check(_find_pickup("gui_xu_xuan_jia") != null, "必掉秘藏归墟玄甲 gui_xu_xuan_jia 生成")
			_check(_find_pickup("peng_lai_xian_lu") != null, "必掉秘藏蓬莱仙露 peng_lai_xian_lu 生成")
			# ⑦ 经 ExitPortal（240, 220）出归墟海眼
			_player().position = Vector2(240, 200)
			_next = _t + 0.6
			_step = 12
		12:
			Input.action_press("up")
			_next = _t + 0.2
			_step = 13
		13:
			Input.action_release("up")
			_next = _t + 0.8
			_step = 14
		14:
			_check(current_scene.get_node_or_null("GuiXuHaiYan") == null, "归墟海眼已卸载")
			_check(_player().get_parent() == current_scene, "玩家回到蓬莱仙岛")
			_check(int(_player().get("suppressed_realm")) == -1, "出秘境修为压制已还原 -1")
			var pos = _player().global_position
			_check(abs(pos.x - 2420.0) < 40.0, "出秘境回到归墟海眼门口（x=%.0f）" % pos.x)
			# 西端返东海仙渡门 ReturnDongshengGate（x=60）返航 main.tscn
			_player().global_position = Vector2(60, 210)
			_next = _t + 0.6
			_step = 15
		15:
			Input.action_press("up")
			_next = _t + 0.2
			_step = 16
		16:
			Input.action_release("up")
			_next = _t + 1.5
			_step = 17
		17:
			var sc_back = String(current_scene.scene_file_path)
			_check(sc_back.ends_with("main.tscn"), "乘风返东海回到 main.tscn: " + sc_back)
			if _fail == 0:
				print("[TEST] ALL PASS")
			else:
				print("[TEST] ", _fail, " FAILURES")
			return true
	return false
