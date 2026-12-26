#include "quest_system.h"

#include "currency_system.h"
#include "enemy_database.h"
#include "../nodes/enemy.h"
#include "../nodes/player.h"
#include "../utils/text.h"

#include <godot_cpp/classes/file_access.hpp>
#include <godot_cpp/classes/json.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

#include <utility>
#include <vector>

import mcpp_kaki.cultivation;
import mcpp_kaki.inventory;
import mcpp_kaki.utils;

namespace godot {

static PackedStringArray _quest_lines(const Variant &p_value) {
	if (p_value.get_type() == Variant::PACKED_STRING_ARRAY)
		return p_value;
	PackedStringArray out;
	if (p_value.get_type() == Variant::ARRAY) {
		Array values = p_value;
		for (int i = 0; i < values.size(); i++)
			out.append(String(values[i]));
	}
	return out;
}

void QuestSystem::_bind_methods() {
	ClassDB::bind_method(D_METHOD("set_player", "player"), &QuestSystem::set_player);
	ClassDB::bind_method(D_METHOD("get_player"), &QuestSystem::get_player);
	ClassDB::bind_method(D_METHOD("has_quest", "id"), &QuestSystem::has_quest);
	ClassDB::bind_method(D_METHOD("accept_quest", "id"), &QuestSystem::accept_quest);
	ClassDB::bind_method(D_METHOD("turn_in_quest", "id"), &QuestSystem::turn_in_quest);
	ClassDB::bind_method(D_METHOD("advance_quest", "id"), &QuestSystem::advance_quest);
	ClassDB::bind_method(D_METHOD("get_quest_state", "id"), &QuestSystem::get_quest_state);
	ClassDB::bind_method(D_METHOD("get_progress", "id"), &QuestSystem::get_progress);
	ClassDB::bind_method(D_METHOD("get_objective_count", "id"), &QuestSystem::get_objective_count);
	ClassDB::bind_method(D_METHOD("get_quest_title", "id"), &QuestSystem::get_quest_title);
	ClassDB::bind_method(D_METHOD("get_giver", "id"), &QuestSystem::get_giver);
	ClassDB::bind_method(D_METHOD("get_description", "id"), &QuestSystem::get_description);
	ClassDB::bind_method(D_METHOD("get_objective_text", "id"), &QuestSystem::get_objective_text);
	ClassDB::bind_method(D_METHOD("get_reward_text", "id"), &QuestSystem::get_reward_text);
	ClassDB::bind_method(D_METHOD("get_dialogue", "id"), &QuestSystem::get_dialogue);
	ClassDB::bind_method(D_METHOD("get_quest_list", "accepted_only"), &QuestSystem::get_quest_list, DEFVAL(true));
	ClassDB::bind_method(D_METHOD("get_last_message"), &QuestSystem::get_last_message);
	ClassDB::bind_method(D_METHOD("save_to_dict"), &QuestSystem::save_to_dict);
	ClassDB::bind_method(D_METHOD("load_from_dict", "data"), &QuestSystem::load_from_dict);

	ADD_SIGNAL(MethodInfo("quest_updated", PropertyInfo(Variant::STRING, "quest_id"), PropertyInfo(Variant::INT, "state")));
	ADD_SIGNAL(MethodInfo("quest_completed", PropertyInfo(Variant::STRING, "quest_id")));
}

void QuestSystem::_ready() {
	_ensure_defs_loaded();
	SignalBus *bus = SignalBus::get_singleton();
	if (bus)
		bus->connect("enemy_killed", callable_mp(this, &QuestSystem::_on_enemy_killed));
}

void QuestSystem::set_player(Player *p_player) {
	if (_player == p_player)
		return;
	if (_player && _player->get_inventory() &&
		_player->get_inventory()->is_connected("inventory_changed", callable_mp(this, &QuestSystem::_on_inventory_changed)))
		_player->get_inventory()->disconnect("inventory_changed", callable_mp(this, &QuestSystem::_on_inventory_changed));
	_player = p_player;
	if (_player && _player->get_inventory())
		_player->get_inventory()->connect("inventory_changed", callable_mp(this, &QuestSystem::_on_inventory_changed));
	_ensure_defs_loaded();
	for (int i = 0; i < _defs.size(); i++) {
		Dictionary def = _defs[i];
		_sync_collect_quest(String(def.get("id", "")));
	}
}

void QuestSystem::_ensure_defs_loaded() {
	if (_loaded)
		return;
	_loaded = true;
	const String path = "res://data/quests.json";
	if (FileAccess::file_exists(path)) {
		Variant parsed = JSON::parse_string(FileAccess::get_file_as_string(path));
		if (parsed.get_type() == Variant::ARRAY) {
			Array candidates = parsed;
			for (int i = 0; i < candidates.size(); i++) {
				if (candidates[i].get_type() != Variant::DICTIONARY)
					continue;
				Dictionary def = candidates[i];
				if (!String(def.get("id", "")).is_empty() && def.get("objective", Variant()).get_type() == Variant::DICTIONARY)
					_defs.push_back(def);
			}
		} else {
			UtilityFunctions::printerr(TXT("QuestSystem: quests.json 顶层须为数组"));
		}
	}
	if (_defs.is_empty()) {
		UtilityFunctions::printerr(TXT("QuestSystem: 无可用任务定义，使用硬编码兜底"));
		_load_fallback_defs();
	}
}

void QuestSystem::_load_fallback_defs() {
	_defs.clear();
	Dictionary hunt;
	hunt["id"] = "luoxia_exterminate";
	hunt["title"] = TXT("村外除患");
	hunt["giver"] = TXT("王村长");
	hunt["description"] = TXT("村外的山魈滋扰路人，替村民除去此患。");
	Dictionary hunt_obj;
	hunt_obj["type"] = "kill";
	hunt_obj["target"] = "shan_xiao";
	hunt_obj["count"] = 1;
	hunt["objective"] = hunt_obj;
	Dictionary hunt_reward;
	hunt_reward["cultivation"] = 30;
	hunt_reward["spirit_stones"] = 20;
	Dictionary hunt_items;
	hunt_items["healing_pill"] = 1;
	hunt_reward["items"] = hunt_items;
	hunt["rewards"] = hunt_reward;
	PackedStringArray hunt_offer;
	hunt_offer.append(TXT("村外有山魈作乱，过往行商苦不堪言。"));
	hunt_offer.append(TXT("若你肯出手除去它，村中必有酬谢。"));
	hunt["offer_lines"] = hunt_offer;
	PackedStringArray hunt_active;
	hunt_active.append(TXT("山魈仍在村外游荡，务必小心。"));
	hunt["active_lines"] = hunt_active;
	PackedStringArray hunt_ready;
	hunt_ready.append(TXT("好！山路总算能安生些了，这些谢礼请收下。"));
	hunt["ready_lines"] = hunt_ready;
	PackedStringArray hunt_done;
	hunt_done.append(TXT("托你的福，村里近日安宁多了。"));
	hunt["done_lines"] = hunt_done;
	_defs.push_back(hunt);

	Dictionary gather;
	gather["id"] = "herb_gathering";
	gather["title"] = TXT("采集止血草");
	gather["giver"] = TXT("采药人");
	gather["description"] = TXT("采药人需要三株止血草配药，可在落霞村外围寻得。");
	Dictionary gather_obj;
	gather_obj["type"] = "collect";
	gather_obj["target"] = "zhi_xue_cao";
	gather_obj["count"] = 3;
	gather_obj["consume"] = true;
	gather["objective"] = gather_obj;
	Dictionary gather_reward;
	gather_reward["cultivation"] = 40;
	gather_reward["spirit_stones"] = 15;
	Dictionary gather_items;
	gather_items["qi_pill"] = 1;
	gather_reward["items"] = gather_items;
	gather["rewards"] = gather_reward;
	PackedStringArray gather_offer;
	gather_offer.append(TXT("我正缺三株止血草配药，附近草坡便能寻到。"));
	gather_offer.append(TXT("采来交给我，酬劳绝不会少。"));
	gather["offer_lines"] = gather_offer;
	PackedStringArray gather_active;
	gather_active.append(TXT("止血草叶缘泛红，采满三株再来找我。"));
	gather["active_lines"] = gather_active;
	PackedStringArray gather_ready;
	gather_ready.append(TXT("正是这三株！药材够了，谢礼拿好。"));
	gather["ready_lines"] = gather_ready;
	PackedStringArray gather_done;
	gather_done.append(TXT("药已经配好了，日后行走山野多加小心。"));
	gather["done_lines"] = gather_done;
	_defs.push_back(gather);
}

Dictionary QuestSystem::_get_def(const String &p_id) const {
	for (int i = 0; i < _defs.size(); i++) {
		Dictionary def = _defs[i];
		if (String(def.get("id", "")) == p_id)
			return def;
	}
	return Dictionary();
}

Dictionary QuestSystem::_get_state_data(const String &p_id) const {
	return _states.get(p_id, Dictionary());
}

Dictionary QuestSystem::_get_objective(const String &p_id) const {
	return _get_def(p_id).get("objective", Dictionary());
}

bool QuestSystem::has_quest(const String &p_id) const {
	return !_get_def(p_id).is_empty();
}

int QuestSystem::get_objective_count(const String &p_id) const {
	return Math::max(1, int(_get_objective(p_id).get("count", 1)));
}

int QuestSystem::get_progress(const String &p_id) const {
	Dictionary state = _get_state_data(p_id);
	if (state.is_empty())
		return 0;
	int progress = Math::clamp(int(state.get("progress", 0)), 0, get_objective_count(p_id));
	Dictionary objective = _get_objective(p_id);
	if (String(objective.get("type", "")) == "collect" && _player && _player->get_inventory() &&
		!bool(state.get("completed", false))) {
		progress = Math::min(get_objective_count(p_id),
			_player->get_inventory()->get_item_count(StringName(String(objective.get("target", "")))));
	}
	return progress;
}

int QuestSystem::get_quest_state(const String &p_id) const {
	Dictionary state = _get_state_data(p_id);
	if (state.is_empty() || !bool(state.get("accepted", false)))
		return NOT_ACCEPTED;
	if (bool(state.get("completed", false)))
		return COMPLETED;
	return get_progress(p_id) >= get_objective_count(p_id) ? READY : ACTIVE;
}

bool QuestSystem::accept_quest(const String &p_id) {
	_ensure_defs_loaded();
	if (!has_quest(p_id) || get_quest_state(p_id) != NOT_ACCEPTED)
		return false;
	Dictionary def = _get_def(p_id);
	int min_realm = int(def.get("min_realm", 0));
	if (_player && _player->get_cultivation() && _player->get_cultivation()->get_realm_index() < min_realm) {
		_last_message = TXT("境界不足，暂时无法接取此任务");
		return false;
	}
	Dictionary state;
	state["accepted"] = true;
	state["completed"] = false;
	state["progress"] = 0;
	_states[p_id] = state;
	_sync_collect_quest(p_id);
	_last_message = TXT("已接取任务：") + get_quest_title(p_id);
	_emit_updated(p_id);
	return true;
}

void QuestSystem::_sync_collect_quest(const String &p_id) {
	Dictionary state = _get_state_data(p_id);
	if (state.is_empty() || bool(state.get("completed", false)) ||
		String(_get_objective(p_id).get("type", "")) != "collect" || !_player || !_player->get_inventory())
		return;
	int old_progress = int(state.get("progress", 0));
	int progress = Math::min(get_objective_count(p_id),
		_player->get_inventory()->get_item_count(StringName(String(_get_objective(p_id).get("target", "")))));
	if (old_progress == progress)
		return;
	state["progress"] = progress;
	_states[p_id] = state;
	_emit_updated(p_id);
}

void QuestSystem::_on_inventory_changed() {
	_ensure_defs_loaded();
	for (int i = 0; i < _defs.size(); i++) {
		Dictionary def = _defs[i];
		_sync_collect_quest(String(def.get("id", "")));
	}
}

void QuestSystem::_on_enemy_killed(Object *p_enemy, Object *p_killer) {
	if (p_killer != _player || !_player)
		return;
	Enemy *enemy = Object::cast_to<Enemy>(p_enemy);
	if (!enemy)
		return;
	_ensure_defs_loaded();
	for (int i = 0; i < _defs.size(); i++) {
		Dictionary def = _defs[i];
		String id = String(def.get("id", ""));
		Dictionary objective = _get_objective(id);
		if (get_quest_state(id) != ACTIVE || String(objective.get("type", "")) != "kill")
			continue;
		String target = String(objective.get("target", ""));
		if (!target.is_empty() && target != enemy->get_enemy_id())
			continue;
		Dictionary state = _get_state_data(id);
		state["progress"] = Math::min(get_objective_count(id), int(state.get("progress", 0)) + 1);
		_states[id] = state;
		_emit_updated(id);
	}
}

bool QuestSystem::turn_in_quest(const String &p_id) {
	_ensure_defs_loaded();
	if (get_quest_state(p_id) != READY || !_player) {
		_last_message = TXT("任务目标尚未完成");
		return false;
	}
	Dictionary objective = _get_objective(p_id);
	Inventory *inventory = _player->get_inventory();
	if (bool(objective.get("consume", false))) {
		StringName target = StringName(String(objective.get("target", "")));
		if (!inventory || inventory->get_item_count(target) < get_objective_count(p_id)) {
			_last_message = TXT("交付所需物品不足");
			return false;
		}
	}

	// 物品奖励先落包；任一失败就回滚本轮已加物品，不发其余奖励、不完成任务。
	Dictionary rewards = _get_def(p_id).get("rewards", Dictionary());
	Dictionary items = rewards.get("items", Dictionary());
	Array item_ids = items.keys();
	std::vector<std::pair<StringName, int>> before;
	if (!inventory && !item_ids.is_empty()) {
		_last_message = TXT("背包尚未就绪，无法发放奖励");
		return false;
	}
	for (int i = 0; i < item_ids.size(); i++) {
		StringName id = StringName(String(item_ids[i]));
		before.push_back({ id, inventory->get_item_count(id) });
		if (!inventory->add_item(id, int(items[item_ids[i]]))) {
			for (const auto &entry : before) {
				int added = inventory->get_item_count(entry.first) - entry.second;
				if (added > 0)
					inventory->remove_item(entry.first, added);
			}
			_last_message = TXT("背包空间不足，任务奖励尚未发放");
			return false;
		}
	}

	if (bool(objective.get("consume", false)))
		inventory->remove_item(StringName(String(objective.get("target", ""))), get_objective_count(p_id));
	double cultivation = double(rewards.get("cultivation", 0.0));
	if (cultivation > 0.0)
		_player->gain_spiritual_energy(cultivation);
	int stones = int(rewards.get("spirit_stones", 0));
	if (stones > 0 && CurrencySystem::get_singleton())
		CurrencySystem::get_singleton()->add(CurrencySystem::TIER_LOW, stones);

	Dictionary state = _get_state_data(p_id);
	state["accepted"] = true;
	state["completed"] = true;
	state["progress"] = get_objective_count(p_id);
	_states[p_id] = state;
	_last_message = TXT("任务完成：") + get_quest_title(p_id);
	_emit_updated(p_id);
	emit_signal("quest_completed", p_id);
	if (SignalBus *bus = SignalBus::get_singleton())
		bus->emit_signal("quest_completed", p_id);
	return true;
}

bool QuestSystem::advance_quest(const String &p_id) {
	int state = get_quest_state(p_id);
	if (state == NOT_ACCEPTED)
		return accept_quest(p_id);
	if (state == READY)
		return turn_in_quest(p_id);
	return false;
}

String QuestSystem::get_quest_title(const String &p_id) const {
	return String(_get_def(p_id).get("title", p_id));
}

String QuestSystem::get_giver(const String &p_id) const {
	return String(_get_def(p_id).get("giver", ""));
}

String QuestSystem::get_description(const String &p_id) const {
	return String(_get_def(p_id).get("description", ""));
}

String QuestSystem::_get_target_name(const String &p_type, const String &p_target) const {
	if (p_type == "kill") {
		if (const EnemyDef *def = EnemyDatabase::get_def(p_target))
			return def->name;
	} else if (ItemDatabase::get_singleton()) {
		if (const Item *item = ItemDatabase::get_singleton()->get_item(StringName(p_target)))
			return item->name;
	}
	return p_target;
}

String QuestSystem::get_objective_text(const String &p_id) const {
	Dictionary objective = _get_objective(p_id);
	String type = String(objective.get("type", ""));
	String target = String(objective.get("target", ""));
	String name = _get_target_name(type, target);
	String prefix = type == "collect" ? LOC("收集 ") : LOC("讨伐 ");
	return prefix + LOC(name) + " " + String::num_int64(get_progress(p_id)) + "/" + String::num_int64(get_objective_count(p_id));
}

String QuestSystem::get_reward_text(const String &p_id) const {
	Dictionary rewards = _get_def(p_id).get("rewards", Dictionary());
	PackedStringArray parts;
	int cultivation = int(rewards.get("cultivation", 0));
	if (cultivation > 0)
		parts.append(LOC("修为 ") + String::num_int64(cultivation));
	int stones = int(rewards.get("spirit_stones", 0));
	if (stones > 0)
		parts.append(LOC("下品灵石 ") + String::num_int64(stones));
	Dictionary items = rewards.get("items", Dictionary());
	Array ids = items.keys();
	for (int i = 0; i < ids.size(); i++) {
		String id = String(ids[i]);
		parts.append(LOC(_get_target_name("collect", id)) + " ×" + String::num_int64(int(items[ids[i]])));
	}
	return String("  ").join(parts);
}

PackedStringArray QuestSystem::get_dialogue(const String &p_id) const {
	Dictionary def = _get_def(p_id);
	if (def.is_empty())
		return PackedStringArray();
	const char *key = "offer_lines";
	switch (get_quest_state(p_id)) {
		case ACTIVE: key = "active_lines"; break;
		case READY: key = "ready_lines"; break;
		case COMPLETED: key = "done_lines"; break;
		default: break;
	}
	return _quest_lines(def.get(key, Variant()));
}

Array QuestSystem::get_quest_list(bool p_accepted_only) const {
	Array out;
	for (int i = 0; i < _defs.size(); i++) {
		Dictionary def = _defs[i];
		String id = String(def.get("id", ""));
		int state = get_quest_state(id);
		if (p_accepted_only && state == NOT_ACCEPTED)
			continue;
		Dictionary row;
		row["id"] = id;
		row["title"] = get_quest_title(id);
		row["giver"] = get_giver(id);
		row["description"] = get_description(id);
		row["state"] = state;
		row["progress"] = get_progress(id);
		row["target"] = get_objective_count(id);
		row["objective"] = get_objective_text(id);
		row["reward"] = get_reward_text(id);
		out.push_back(row);
	}
	return out;
}

Dictionary QuestSystem::save_to_dict() const {
	Dictionary out;
	Array ids = _states.keys();
	for (int i = 0; i < ids.size(); i++) {
		String id = String(ids[i]);
		Dictionary state = _get_state_data(id);
		Dictionary saved;
		saved["state"] = bool(state.get("completed", false)) ? COMPLETED : ACTIVE;
		saved["progress"] = get_progress(id);
		out[id] = saved;
	}
	return out;
}

void QuestSystem::load_from_dict(const Dictionary &p_data) {
	_ensure_defs_loaded();
	_states.clear();
	Array ids = p_data.keys();
	for (int i = 0; i < ids.size(); i++) {
		String id = String(ids[i]);
		if (!has_quest(id))
			continue;
		Dictionary saved = p_data.get(ids[i], Dictionary());
		Dictionary state;
		state["accepted"] = true;
		state["completed"] = int(saved.get("state", ACTIVE)) == COMPLETED;
		state["progress"] = Math::clamp(int(saved.get("progress", 0)), 0, get_objective_count(id));
		_states[id] = state;
		_sync_collect_quest(id);
	}
	_last_message = String();
	_emit_updated(String());
}

void QuestSystem::_emit_updated(const String &p_id) {
	int state = p_id.is_empty() ? NOT_ACCEPTED : get_quest_state(p_id);
	emit_signal("quest_updated", p_id, state);
	if (SignalBus *bus = SignalBus::get_singleton())
		bus->emit_signal("quest_updated", p_id, state);
}

} // namespace godot
