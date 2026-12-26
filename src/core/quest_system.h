#ifndef CPP_KAKI_QUEST_SYSTEM_H
#define CPP_KAKI_QUEST_SYSTEM_H

#include <godot_cpp/classes/node.hpp>
#include <godot_cpp/variant/array.hpp>
#include <godot_cpp/variant/dictionary.hpp>
#include <godot_cpp/variant/packed_string_array.hpp>
#include <godot_cpp/variant/string.hpp>

namespace godot {

class Player;

// 数据驱动任务系统：接取 → 击杀/采集进度 → 可交付 → 领奖完成。
// 由 GameManager 持有；状态独立存入 data["quests"]，跨场景旅行桥自动携带。
class QuestSystem : public Node {
	GDCLASS(QuestSystem, Node);

public:
	enum QuestState { NOT_ACCEPTED = 0, ACTIVE = 1, READY = 2, COMPLETED = 3 };

	void _ready() override;

	void set_player(Player *p_player);
	Player *get_player() const { return _player; }

	bool has_quest(const String &p_id) const;
	bool accept_quest(const String &p_id);
	bool turn_in_quest(const String &p_id);
	bool advance_quest(const String &p_id); // NPC 对话结束：未接取则接取，可交付则交付

	int get_quest_state(const String &p_id) const;
	int get_progress(const String &p_id) const;
	int get_objective_count(const String &p_id) const;
	String get_quest_title(const String &p_id) const;
	String get_giver(const String &p_id) const;
	String get_description(const String &p_id) const;
	String get_objective_text(const String &p_id) const;
	String get_reward_text(const String &p_id) const;
	PackedStringArray get_dialogue(const String &p_id) const;
	Array get_quest_list(bool p_accepted_only = true) const;
	String get_last_message() const { return _last_message; }

	Dictionary save_to_dict() const;
	void load_from_dict(const Dictionary &p_data);

protected:
	static void _bind_methods();

private:
	Player *_player = nullptr;
	bool _loaded = false;
	Array _defs;
	Dictionary _states; // id → {accepted, completed, progress}
	String _last_message;

	void _ensure_defs_loaded();
	void _load_fallback_defs();
	Dictionary _get_def(const String &p_id) const;
	Dictionary _get_state_data(const String &p_id) const;
	Dictionary _get_objective(const String &p_id) const;
	String _get_target_name(const String &p_type, const String &p_target) const;
	void _on_enemy_killed(Object *p_enemy, Object *p_killer);
	void _on_inventory_changed();
	void _sync_collect_quest(const String &p_id);
	void _emit_updated(const String &p_id);
};

} // namespace godot

#endif // CPP_KAKI_QUEST_SYSTEM_H
