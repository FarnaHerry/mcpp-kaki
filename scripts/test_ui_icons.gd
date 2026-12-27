# UI 图标接线验收测试：覆盖 GridList icon_path、GameHUD Boss 头像与 Buff 图标行、GameMenu 全页图标。
extends SceneTree

var _t := 0.0
var _next := 0.6
var _step := 0
var _pass := 0
var _fail := 0
var _scene: Node = null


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


func _press_key(code: int) -> void:
	var ev := InputEventKey.new()
	ev.keycode = code
	ev.physical_keycode = code
	ev.pressed = true
	Input.parse_input_event(ev)


func _count_visible_textures(node: Node) -> int:
	var n := 0
	for c in node.get_children():
		if c is TextureRect and c.visible and c.texture != null:
			n += 1
		n += _count_visible_textures(c)
	return n


func _process(delta: float) -> bool:
	_t += delta
	if _t < _next:
		return false
	match _step:
		0:
			# 1. 验证 GridList icon_path 支持（24×24 Boss 头像 + 16×16 法宝/技能/功法/能力/宗门）
			var grid = ClassDB.instantiate("GridList")
			_scene.add_child(grid)
			grid.call("set_columns", 3)
			grid.call("set_cell_size", Vector2(80, 24))
			grid.call("set_items", [
				{"text": "修罗王", "icon_path": "res://assets/textures/boss_icons/boss_xue_hai_xiu_luo_wang.png"},
				{"text": "飞剑", "icon_path": "res://assets/textures/artifacts/artifact_fei_jian.png"},
				{"text": "蜀山", "icon_path": "res://assets/textures/sects/sect_shushan.png"},
				{"text": "技能", "icon_path": "res://assets/textures/skills/skill_po_kong_zhan.png"},
				{"text": "功法", "icon_path": "res://assets/textures/gongfas/gongfa_tu_na_jue.png"},
				{"text": "能力", "icon_path": "res://assets/textures/abilities/ability_dash.png"},
			])
			var ok := 0
			for i in range(6):
				var icon = grid.get_child(i).find_child("Icon", true, false)
				if icon != null and icon.visible and icon.texture != null:
					ok += 1
			_check(ok == 6, "GridList icon_path 渲染全部 6 类新图标 (%d/6)" % ok)
			grid.queue_free()

			# 2. 触发 GameHUD Buff 图标行 + BossBar 头像（下一帧检查）；并装配功法/法宝供菜单页验证
			var player = _scene.find_child("Player", true, false)
			if player:
				var gf = player.call("get_gongfa")
				if gf:
					gf.call("equip_gongfa", "mang_niu_jin")
					gf.call("equip_gongfa", "tu_na_jue")
				var ar = player.call("get_artifacts")
				if ar:
					ar.call("acquire", "fei_jian")
					ar.call("acquire", "xuan_tie_ta")
					ar.call("acquire", "zhao_yao_hu")
					ar.call("equip", 1, "fei_jian")
			var hud = _scene.find_child("GameHUD", true, false)
			_check(hud != null, "GameHUD 就位")
			if hud:
				hud.call("on_buffs_changed", [{"id": "buff_chi_yan", "name": "赤焰", "remaining": 30.0}])
				var boss = ClassDB.instantiate("Enemy")
				boss.set("enemy_id", "chi_tong_mo_lang")
				_scene.add_child(boss)
				hud.call("on_boss_fight_update", "赤瞳魔狼", 200.0, 300.0)
			_next = _t + 0.15
			_step = 1
		1:
			var hud = _scene.find_child("GameHUD", true, false)
			var row = hud.find_child("BuffIconRow", true, false) if hud else null
			_check(row != null and row.visible and _count_visible_textures(row) >= 1, "GameHUD Buff 图标行显示 buff_chi_yan")
			var portrait = hud.find_child("BossPortrait", true, false) if hud else null
			_check(portrait != null and portrait.visible and portrait.texture != null, "GameHUD Boss 血条显示赤瞳魔狼头像")
			var hotbar_icon = hud.find_child("SkillIcon6", true, false) if hud else null
			_check(hotbar_icon != null and hotbar_icon.visible and hotbar_icon.texture != null and hotbar_icon.texture.resource_path.ends_with("/skill_po_kong_zhan.png"), "GameHUD 默认 A 槽显示破空斩图标")
			if hud:
				hud.call("on_buffs_changed", [])
				hud.call("on_boss_fight_ended", "赤瞳魔狼")
			Input.action_press("menu")
			Input.action_release("menu")
			_next = _t + 0.15
			_step = 2
		2:
			# 背包 → 能力页
			_press_key(KEY_E)
			_next = _t + 0.15
			_step = 3
		3:
			var menu = _scene.find_child("GameMenu", true, false)
			var n := _count_visible_textures(menu) if menu else 0
			_check(n >= 1, "GameMenu 能力页显示图标 (%d)" % n)
			_press_key(KEY_E) # 能力 → 功法
			_next = _t + 0.15
			_step = 4
		4:
			var menu = _scene.find_child("GameMenu", true, false)
			var n := _count_visible_textures(menu) if menu else 0
			_check(n >= 1, "GameMenu 功法页显示图标 (%d)" % n)
			_press_key(KEY_E) # 功法 → 技能
			_next = _t + 0.15
			_step = 5
		5:
			var menu = _scene.find_child("GameMenu", true, false)
			var n := _count_visible_textures(menu) if menu else 0
			_check(n >= 1, "GameMenu 技能页显示图标 (%d)" % n)
			_press_key(KEY_E) # 技能 → 法宝
			_next = _t + 0.15
			_step = 6
		6:
			var menu = _scene.find_child("GameMenu", true, false)
			var n := _count_visible_textures(menu) if menu else 0
			_check(n >= 1, "GameMenu 法宝页显示图标 (%d)" % n)
			_press_key(KEY_E) # 法宝 → 宗门
			_next = _t + 0.15
			_step = 7
		7:
			var menu = _scene.find_child("GameMenu", true, false)
			var n := _count_visible_textures(menu) if menu else 0
			_check(n >= 4, "GameMenu 宗门页显示 4 枚宗门徽记 (%d)" % n)
			Input.action_press("menu")
			Input.action_release("menu")
			if _fail == 0:
				print("[TEST] ALL PASS: pass=%d fail=%d" % [_pass, _fail])
			else:
				print("[TEST] %d FAILURES: pass=%d" % [_fail, _pass])
			return true
	return false
