# 无 DataLoader 的真实硬编码兜底：60 物品全字段必须与 items.json 一致。
extends SceneTree

const DEFAULTS := {
	"type": 0, "max_stack": 99, "grade": 0,
	"heal_amount": 0.0, "heal_pct": 0.0, "mana_amount": 0.0,
	"energy_amount": 0.0, "fullness_amount": 0.0,
	"buy_price": 0, "sell_price": 0, "currency_tier": -1,
	"breakthrough_bonus": 0.0, "grow_seconds": 0, "equip_slot": -1,
	"attack_bonus": 0.0, "defense_bonus": 0.0, "speed_bonus": 0.0,
}
const NUMERIC_FIELDS := [
	"type", "max_stack", "grade", "heal_amount", "heal_pct", "mana_amount",
	"energy_amount", "fullness_amount", "buy_price", "sell_price", "currency_tier",
	"breakthrough_bonus", "grow_seconds", "equip_slot", "attack_bonus", "defense_bonus", "speed_bonus",
]
const STRING_FIELDS := ["name", "buff_id", "learn_skill", "learn_artifact"]

var _fail := 0
var _ran := false

func _initialize():
	# 故意不创建 DataLoader：ItemDatabase._ready 只能走 _register_items() 硬编码兜底。
	var scene := Node.new()
	scene.name = "ItemFallbackScene"
	root.add_child(scene)
	current_scene = scene
	var db = ClassDB.instantiate("ItemDatabase")
	db.name = "ItemDatabase"
	scene.add_child(db)

func _check(cond: bool, msg: String):
	if cond:
		print("[PASS] ", msg)
	else:
		_fail += 1
		print("[FAIL] ", msg)

func _process(_delta: float) -> bool:
	if _ran:
		return false
	_ran = true
	var db = root.find_child("ItemDatabase", true, false)
	_check(db != null, "无 DataLoader 场景 ItemDatabase 就位")
	_check(root.find_child("DataLoader", true, false) == null, "测试路径确认无 DataLoader")
	if db == null:
		return true
	var parsed = JSON.parse_string(FileAccess.get_file_as_string("res://data/items.json"))
	_check(parsed is Array and parsed.size() == 60, "items.json 读取 60 项")
	if not (parsed is Array):
		return true
	_check(int(db.call("get_item_count")) == parsed.size(), "兜底注册数量与 JSON 一致")
	var mismatches: Array[String] = []
	for expected in parsed:
		var id := String(expected["id"])
		var info: Dictionary = db.call("get_item_info", id)
		if info.is_empty():
			mismatches.append("%s: 兜底缺失" % id)
			continue
		for field in NUMERIC_FIELDS:
			var fallback: Variant = DEFAULTS[field]
			var actual := float(info.get(field, fallback))
			var wanted := float(expected.get(field, fallback))
			if abs(actual - wanted) > 0.0001:
				mismatches.append("%s.%s: %s != JSON %s" % [id, field, actual, wanted])
		for field in STRING_FIELDS:
			if String(info.get(field, "")) != String(expected.get(field, "")):
				mismatches.append("%s.%s: %s != JSON %s" % [id, field, info.get(field, ""), expected.get(field, "")])
		if String(info.get("description", "")) != String(expected.get("desc", "")):
			mismatches.append("%s.description 与 JSON 不一致" % id)
		if bool(info.get("plantable", false)) != bool(expected.get("plantable", false)):
			mismatches.append("%s.plantable 与 JSON 不一致" % id)
		var actual_res: Array = info.get("elem_resist", [])
		var wanted_res: Array = expected.get("elem_resist", [0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0])
		for i in 8:
			if actual_res.size() != 8 or abs(float(actual_res[i]) - float(wanted_res[i])) > 0.0001:
				mismatches.append("%s.elem_resist[%d] 与 JSON 不一致" % [id, i])
	for msg in mismatches:
		print("  [MISMATCH] ", msg)
	_check(mismatches.is_empty(), "60 物品兜底全字段与 JSON 一致（差异 %d）" % mismatches.size())
	if _fail == 0:
		print("[TEST] ALL PASS")
	else:
		print("[TEST] ", _fail, " FAILURES")
	return true
