module;
#include "../nodes/player.h"
#include "../core/enemy_database.h"
#include <godot_cpp/classes/collision_shape2d.hpp>
#include <godot_cpp/classes/color_rect.hpp>
#include <godot_cpp/classes/input_event.hpp>
#include <godot_cpp/classes/label.hpp>
#include <godot_cpp/classes/resource_loader.hpp>
#include <godot_cpp/classes/texture2d.hpp>
#include <godot_cpp/classes/texture_rect.hpp>
#include <godot_cpp/classes/canvas_layer.hpp>
#include <godot_cpp/classes/polygon2d.hpp>
#include <godot_cpp/classes/node2d.hpp>
#include <godot_cpp/classes/area2d.hpp>
#include <godot_cpp/classes/canvas_item.hpp>
#include <godot_cpp/classes/rectangle_shape2d.hpp>
#include <godot_cpp/classes/circle_shape2d.hpp>
#include <godot_cpp/classes/capsule_shape2d.hpp>
#include <godot_cpp/classes/collision_shape2d.hpp>
#include <godot_cpp/variant/array.hpp>
#include <godot_cpp/variant/color.hpp>
#include <godot_cpp/variant/rect2.hpp>

#include "../utils/text.h"
#include "../core/currency_system.h"
#include "../core/game_manager.h"
#include "../core/quest_system.h"

#include <godot_cpp/classes/audio_server.hpp>
#include <godot_cpp/classes/color_rect.hpp>
#include <godot_cpp/classes/config_file.hpp>
#include <godot_cpp/classes/display_server.hpp>
#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/classes/input.hpp>
#include <godot_cpp/classes/input_event_key.hpp>
#include <godot_cpp/classes/input_map.hpp>
#include <godot_cpp/classes/label.hpp>
#include <godot_cpp/classes/os.hpp>
#include <godot_cpp/classes/scene_tree.hpp>
#include <godot_cpp/classes/window.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/core/math.hpp>

#include <map>
#include <string>
#include <vector>

// 熔炼炉数据直读（data/smithing.json，AffixDatabase 模式）
#include <godot_cpp/classes/file_access.hpp>
#include <godot_cpp/classes/json.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

module mcpp_kaki.nodes;
import mcpp_kaki.cultivation;
import mcpp_kaki.core;
import mcpp_kaki.combat;
import mcpp_kaki.inventory;
import mcpp_kaki.utils;
namespace godot {

static const char *TAB_NAMES[] = { "个人信息", "背包", "能力", "功法", "技能", "法宝", "宗门", "云游", "熔炼炉", "任务", "设置", "图鉴" };

static Ref<Texture2D> _load_icon_tex(const String &p_path) {
	if (p_path.is_empty())
		return Ref<Texture2D>();
	ResourceLoader *loader = ResourceLoader::get_singleton();
	if (!loader || !loader->exists(p_path))
		return Ref<Texture2D>();
	return loader->load(p_path);
}

static TextureRect *_make_icon_rect(Node *p_parent, std::vector<CanvasItem *> &p_nodes,
		const Ref<Texture2D> &p_tex, const Vector2 &p_pos, const Vector2 &p_size) {
	if (!p_tex.is_valid())
		return nullptr;
	TextureRect *tr = memnew(TextureRect);
	tr->set_texture(p_tex);
	tr->set_expand_mode(TextureRect::EXPAND_IGNORE_SIZE);
	tr->set_stretch_mode(TextureRect::STRETCH_KEEP_ASPECT_CENTERED);
	tr->set_mouse_filter(Control::MOUSE_FILTER_IGNORE);
	tr->set_position(p_pos);
	tr->set_size(p_size);
	p_parent->add_child(tr);
	p_nodes.push_back(tr);
	return tr;
}

void GameMenu::_bind_methods() {
	ClassDB::bind_method(D_METHOD("reload_keybinds"), &GameMenu::reload_keybinds);
}

void GameMenu::_ready() {
	if (Engine::get_singleton()->is_editor_hint())
		return;

	set_layer(105); // InventoryPanel(110) 之下
	set_process_mode(Node::PROCESS_MODE_ALWAYS);
	set_process_input(true);

	_dim = memnew(ColorRect);
	_dim->set_color(Color(0, 0, 0, 0.78f));
	_dim->set_anchors_preset(Control::PRESET_FULL_RECT);
	add_child(_dim);

	// 页签条：独立高层级，背包页(110)之上仍可见
	_tabs_layer = memnew(CanvasLayer);
	_tabs_layer->set_layer(130);
	add_child(_tabs_layer);

	for (int i = 0; i < PAGE_COUNT; i++) {
		Label *t = memnew(Label);
		t->set_text(LOC(TAB_NAMES[i]));
		t->add_theme_font_size_override("font_size", 9);
		t->set_position(Vector2(34 + i * 36, 12));
		_tabs_layer->add_child(t);
		_tab_labels[i] = t;
	}

	_hint_label = memnew(Label);
	_hint_label->add_theme_font_size_override("font_size", 8);
	_hint_label->add_theme_color_override("font_color", Color(0.6f, 0.6f, 0.6f));
	_hint_label->set_position(Vector2(140, 252));
	_tabs_layer->add_child(_hint_label);

	// 托管背包面板（bootstrap 已创建）
	Node *inv = get_parent()->get_node_or_null(NodePath("InventoryPanel"));
	_inv_panel = Object::cast_to<InventoryPanel>(inv);
	if (_inv_panel) {
		_inv_panel->set_external_drive(true);
	}

	// 监听语言切换，刷新菜单文字
	SignalBus *sb = SignalBus::get_singleton();
	if (sb) {
		sb->connect("language_changed", Callable(this, "_on_language_changed"));
	}

	_load_settings();
	_load_keybinds();
	_apply_volume();
	_apply_display();

	_dim->set_visible(false);
	_tabs_layer->set_visible(false);
}

Player *GameMenu::_find_player() {
	Node *scene = get_tree()->get_current_scene();
	if (!scene) return nullptr;
	return Object::cast_to<Player>(scene->find_child("Player", true, false));
}

// ============================================================
// 开关与切页
// ============================================================

void GameMenu::_open_menu(int p_page) {
	_open = true;
	_restore_pause = get_tree()->is_paused();
	get_tree()->set_pause(true);
	_player = _find_player();
	// 云游页数据源：惰性查找（WorldCommon 中 ContinentManager 在 GameMenu 之后创建，
	// _ready 时还未存在；且旅行换场景后本对象整个重建）
	Node *scene = get_tree()->get_current_scene();
	_continent_mgr = scene ? Object::cast_to<ContinentManager>(scene->find_child("ContinentManager", true, false)) : nullptr;
	_page = p_page;
	_dim->set_visible(true);
	_tabs_layer->set_visible(true);
	_rebuild_page();
}

void GameMenu::_close_menu() {
	_open = false;
	_keybind_open = false;
	_keybind_capture = -1;
	if (_inv_panel) _inv_panel->close();
	for (CanvasItem *n : _page_nodes) {
		if (n) n->queue_free();
	}
	_page_nodes.clear();
	_dim->set_visible(false);
	_tabs_layer->set_visible(false);
	get_tree()->set_pause(_restore_pause); // 嵌套暂停：叙事 overlay 期间打开则还原为暂停
}

void GameMenu::_switch_page(int p_page) {
	_keybind_open = false; // 键位子页随翻页退出
	_keybind_capture = -1;
	_page = (p_page + PAGE_COUNT) % PAGE_COUNT;
	_rebuild_page();
}

void GameMenu::_input(const Ref<InputEvent> &p_event) {
	if (!_open) return;
	Ref<InputEventKey> k = p_event;
	if (k.is_null() || !k->is_pressed() || k->is_echo()) return;

	// 键位捕获态最优先：吃掉一切键（含 Q/E/ESC），按下者即新绑定
	if (_keybind_open && _keybind_capture >= 0) {
		int32_t phys = (int32_t)k->get_physical_keycode();
		if (phys == 0) phys = (int32_t)k->get_keycode();
		if (phys == KEY_ESCAPE) {
			// ESC=取消捕获；记当帧，_process 的 menu 轮询同帧不再退层/关菜单
			_keybind_capture = -1;
			_keybind_cancel_frame = Engine::get_singleton()->get_process_frames();
			_refresh_settings_page();
		} else if (phys > 0) {
			_capture_keybind(_keybind_capture, phys);
		}
		return;
	}

	// Q/E 翻页任何行都生效（设置页 ←/→ 音量/语言调节走 _process，互不干扰）。
	// 菜单打开即暂停，Q/E 在此翻页与正常游戏中的 Q/E 技能键分属两态，不冲突。
	if (k->get_keycode() == KEY_Q) {
		_switch_page(_page - 1);
		return;
	}
	if (k->get_keycode() == KEY_E) {
		_switch_page(_page + 1);
		return;
	}
}

void GameMenu::_refresh_tabs() {
	for (int i = 0; i < PAGE_COUNT; i++) {
		if (i == _page) {
			_tab_labels[i]->add_theme_color_override("font_color", Color(1.0f, 0.9f, 0.5f));
		} else {
			_tab_labels[i]->add_theme_color_override("font_color", Color(0.65f, 0.65f, 0.65f));
		}
	}
}

void GameMenu::_set_hint(const String &p_text) {
	_hint_label->set_text(p_text);
}

// ============================================================
// 页面构建
// ============================================================

void GameMenu::_rebuild_page() {
	for (CanvasItem *n : _page_nodes) {
		if (n) n->queue_free();
	}
	_page_nodes.clear();
	_refresh_tabs();

	switch (_page) {
		case PAGE_PROFILE:
			if (_inv_panel) _inv_panel->close();
			_build_profile_page();
			_set_hint(LOC("Q/E 切换页  ESC 关闭"));
			break;
		case PAGE_INVENTORY:
			if (_inv_panel) _inv_panel->open();
			_set_hint(LOC("Q/E 切换页  ↑/↓ 选择  ←/→ 列移  ↑筛选  X 使用/装备  ESC 关闭"));
			break;
		case PAGE_ABILITY:
			if (_inv_panel) _inv_panel->close();
			_build_ability_page();
			_set_hint(LOC("Q/E 切换页  ESC 关闭"));
			break;
		case PAGE_GONGFA:
			if (_inv_panel) _inv_panel->close();
			_build_gongfa_page();
			_set_hint(LOC("Q/E 切换页  ESC 关闭"));
			break;
		case PAGE_SKILL:
			if (_inv_panel) _inv_panel->close();
			_build_skill_page();
			_set_hint(LOC("Q/E 切换页  ESC 关闭"));
			break;
		case PAGE_ARTIFACT:
			if (_inv_panel) _inv_panel->close();
			_build_artifact_page();
			_set_hint(LOC("Q/E 切换页  ↑/↓ 选法宝  X 设本命  A~H 装入对应槽  ESC 关闭"));
			break;
		case PAGE_SECT:
			if (_inv_panel) _inv_panel->close();
			_build_sect_page();
			_set_hint(LOC("Q/E 切换页  ↑/↓ 选宗  X 拜入/叛门  ESC 关闭"));
			break;
		case PAGE_TRAVEL:
			if (_inv_panel) _inv_panel->close();
			_build_travel_page();
			_set_hint(LOC("Q/E 切换页  ↑↓←→ 选洲  X 前往  ESC 关闭"));
			break;
		case PAGE_ALCHEMY:
			if (_inv_panel) _inv_panel->close();
			_build_forge_page();
			_set_hint(LOC("Q/E 切页  ↑/↓←/→ 选配方  X 炼制/铸造  ↑到顶进侧边栏"));
			break;
		case PAGE_QUEST:
			if (_inv_panel) _inv_panel->close();
			_build_quest_page();
			_set_hint(LOC("Q/E 切换页  ↑/↓←/→ 选任务  ESC 关闭"));
			break;
		case PAGE_SETTINGS:
			if (_inv_panel) _inv_panel->close();
			_build_settings_page();
			_set_hint(LOC("Q/E 切换页  ↑/↓ 选择  ←/→ 调节  X 确认  ESC 关闭"));
			break;
		case PAGE_BESTIARY:
			if (_inv_panel) _inv_panel->close();
			_build_bestiary_page();
			_set_hint(LOC("Q/E 切换页  ↑/↓←/→ 选条目  X 备注  ↑顶行/←左列进分类  ESC 关闭"));
			break;
	}
}

void GameMenu::_build_profile_page() {
	Label *title = memnew(Label);
	title->set_text(LOC("—— 个人信息 ——"));
	title->add_theme_font_size_override("font_size", 13);
	title->add_theme_color_override("font_color", Color(1.0f, 0.9f, 0.5f));
	title->set_position(Vector2(195, 40));
	add_child(title);
	_page_nodes.push_back(title);

	Player *p = _player;
	CultivationSystem *cult = p ? p->get_cultivation() : nullptr;

	// 寿元：从 GameManager 的 SoulLedgerSystem 读取（簿上/实际；负值=无限）
	int ledger_ls = 100, actual_ls = 100;
	Node *scene = get_tree()->get_current_scene();
	Node *gm = scene ? scene->get_node_or_null(NodePath("GameManager")) : nullptr;
	if (gm) {
		Object *ledger = gm->call("get_soul_ledger");
		if (ledger) {
			ledger_ls = int(ledger->call("get_ledger_lifespan"));
			actual_ls = int(ledger->call("get_actual_lifespan"));
		}
	}

	auto fmt = [](double v) -> String { return String::num_int64(int64_t(Math::round(v))); };

	auto add_line = [&](const String &label, const String &value, float y) {
		Label *l = memnew(Label);
		l->set_text(label + TXT("：") + value);
		l->add_theme_font_size_override("font_size", 9);
		l->add_theme_color_override("font_color", Color(0.85f, 0.85f, 0.85f));
		l->set_position(Vector2(90, y));
		add_child(l);
		_page_nodes.push_back(l);
	};

	float y = 70.0f;
	add_line(LOC("境界"), cult ? cult->get_full_title() : LOC("凡人"), y); y += 16.0f;
	add_line(LOC("生命"), p ? fmt(p->get_max_health()) : TXT("0"), y); y += 16.0f;
	add_line(LOC("灵力"), cult ? fmt(cult->get_max_mana()) : TXT("0"), y); y += 16.0f;
	// 回复速度
	{
		double mana_regen_rate = cult ? (cult->get_max_mana() * 0.02 * cult->get_mana_regen_mult()) : 0.0;
		double mana_regen_pct = 2.0 * (cult ? cult->get_mana_regen_mult() : 1.0);
		add_line(LOC("灵力回复"), fmt(mana_regen_rate) + TXT("/s  (") + String::num(mana_regen_pct, 1) + TXT("%)"), y); y += 16.0f;
	}
	// 生命回复：目前无非打坐被动回复，显示 0，预留显示 buff/技能加成
	{
		add_line(LOC("生命回复"), TXT("0/s"), y); y += 16.0f;
	}
	add_line(LOC("攻击"), p ? fmt(p->get_effective_attack()) : TXT("0"), y); y += 16.0f;
	add_line(LOC("防御"), p ? fmt(p->get_effective_defense()) : TXT("0"), y); y += 16.0f;
	add_line(LOC("速度"), p ? fmt(p->move_speed) : TXT("0"), y); y += 16.0f;
	add_line(LOC("饱食"), (p ? fmt(p->get_fullness()) : TXT("0")) + TXT(" / ") + (p ? fmt(p->get_max_fullness()) : TXT("0")), y); y += 16.0f;
	add_line(LOC("寿元"), String::num_int64(ledger_ls) + TXT(" / ") + (actual_ls < 0 ? TXT("∞") : String::num_int64(actual_ls)), y);
}

void GameMenu::_build_placeholder_page(const String &p_title, const PackedStringArray &p_lines) {
	Label *title = memnew(Label);
	title->set_text(LOC("—— ") + p_title + LOC(" ——"));
	title->add_theme_font_size_override("font_size", 13);
	title->add_theme_color_override("font_color", Color(1.0f, 0.9f, 0.5f));
	title->set_position(Vector2(195, 40));
	add_child(title);
	_page_nodes.push_back(title);

	for (int i = 0; i < p_lines.size(); i++) {
		Label *l = memnew(Label);
		l->set_text(p_lines[i]);
		l->add_theme_font_size_override("font_size", 9);
		l->add_theme_color_override("font_color", Color(0.85f, 0.85f, 0.85f));
		l->set_position(Vector2(90, 70 + i * 16));
		add_child(l);
		_page_nodes.push_back(l);
	}
}

// ============================================================
// 能力页（DNF 式技能树总览 v1：主动/被动分区，只读）
// ============================================================

void GameMenu::_build_ability_page() {
	// 能力表数据驱动（data/abilities.json → AbilityManager::ensure_defs_loaded，
	// 数组序=显示序：主动 15 + 被动 7），名称/解锁条件文本不再硬编码于此
	AbilityManager *am = _player ? _player->get_ability_manager() : nullptr;
	AbilityManager::ensure_defs_loaded();

	auto build_column = [&](bool active, const String &header, float x, int cols, float w) {
		Label *h = memnew(Label);
		h->set_text(header);
		h->add_theme_font_size_override("font_size", 11);
		h->add_theme_color_override("font_color", Color(1.0f, 0.9f, 0.5f));
		h->set_position(Vector2(x, 36));
		add_child(h);
		_page_nodes.push_back(h);

		Array items;
		for (int i = 0; i < AbilityManager::get_ability_count(); i++) {
			const AbilityManager::AbilityDef *def = AbilityManager::get_ability(i);
			if (!def || def->active != active)
				continue;
			bool unlocked = def->innate || (am && am->has_ability(StringName(def->id)));
			Dictionary cell;
			cell["icon_path"] = "res://assets/textures/abilities/ability_" + String(def->id) + ".png";
			if (unlocked) {
				cell["text"] = LOC("✓") + LOC(def->name);
				cell["color"] = Color(0.55f, 0.95f, 0.55f, 1.0f);
			} else {
				cell["text"] = LOC("✗") + LOC(def->name) + LOC("·") + LOC(def->cond);
				cell["dim"] = true;
			}
			items.push_back(cell);
		}
		GridList *grid = memnew(GridList);
		grid->set_position(Vector2(x, 54));
		grid->set_size(Vector2(w, 168));
		add_child(grid);
		grid->set_columns(cols);
		grid->set_cell_size(Vector2(w / float(cols), 21));
		grid->set_items(items);
		grid->set_active(false); // 只读总览：无选中高亮
		_page_nodes.push_back(grid);
	};

	build_column(true, LOC("— 主动 —"), 60.0f, 2, 200.0f);
	build_column(false, LOC("— 被动 —"), 280.0f, 1, 170.0f);

	// 威压/灵压（先天战技，不占 AbilityManager 槽；凡人期即可施放，仅灵力门控）
	{
		Label *ph = memnew(Label);
		ph->set_text(LOC("— 战技 —"));
		ph->add_theme_font_size_override("font_size", 9);
		ph->add_theme_color_override("font_color", Color(0.9f, 0.75f, 0.4f));
		ph->set_position(Vector2(60, 225));
		add_child(ph);
		_page_nodes.push_back(ph);

		Label *v = memnew(Label);
		v->set_text(LOC("✓ 威压 U  — 慑服低阶（耗灵30 cd8s）"));
		v->add_theme_font_size_override("font_size", 8);
		v->add_theme_color_override("font_color", Color(0.55f, 0.9f, 0.55f));
		v->set_position(Vector2(60, 238));
		add_child(v);
		_page_nodes.push_back(v);

		Label *r = memnew(Label);
		r->set_text(LOC("✓ 灵压 I  — 法伤低阶/镇杀（耗灵60 cd15s）"));
		r->add_theme_font_size_override("font_size", 8);
		r->add_theme_color_override("font_color", Color(0.55f, 0.9f, 0.55f));
		r->set_position(Vector2(60, 250));
		add_child(r);
		_page_nodes.push_back(r);
	}
}

// ============================================================
// 功法页（炼体/练气双槽 + 熟练进度 + 加成总览）
// ============================================================

// 功法品级五色直接用全项目统一 grade_color（inventory.cppm）：
// 黄→0白 / 玄→1蓝 / 地→2紫 / 天→3金 / 仙→4青

void GameMenu::_build_gongfa_page() {
	Label *title = memnew(Label);
	title->set_text(LOC("—— 功法 ——"));
	title->add_theme_font_size_override("font_size", 13);
	title->add_theme_color_override("font_color", Color(1.0f, 0.9f, 0.5f));
	title->set_position(Vector2(195, 36));
	add_child(title);
	_page_nodes.push_back(title);

	GongfaSystem *gf = _player ? _player->get_gongfa() : nullptr;

	auto slot_text = [&](GongfaSystem::School school, Color &r_line1_color) -> PackedStringArray {
		PackedStringArray out;
		const GongfaSystem::SlotState &slot = gf ? gf->get_slot(school) : GongfaSystem::SlotState();
		if (!gf || slot.empty()) {
			out.append(LOC("（空）"));
			return out;
		}
		const GongfaSystem::Def *def = GongfaSystem::find_def(slot.id);
		if (!def) {
			out.append(LOC("（空）"));
			return out;
		}
		// 仙品显示：先天仙品（grade==GRADE_XIAN）或后天仙化（飞升晋升），名前缀「仙·」
		const bool xian = (def->grade == GongfaSystem::GRADE_XIAN) || gf->is_xian_promoted();
		String disp_name = (xian ? String(LOC("仙·")) : String()) + LOC(def->name);
		String gname = xian ? LOC("仙品") : GongfaSystem::grade_name(def->grade);
		r_line1_color = grade_color(xian ? 4 : (int)def->grade);
		String line1 = disp_name + LOC("  ") + gname +
			LOC("  第") + String::num_int64(slot.layer) + LOC("/") + String::num_int64(def->max_layer) + LOC("层");
		out.append(line1);
		if (slot.layer >= def->max_layer) {
			out.append(LOC("熟练: 圆满"));
		} else {
			float pct = slot.prof / gf->prof_threshold(slot.layer) * 100.0f;
			out.append(LOC("熟练: ") + String::num(pct, 0) + LOC("%"));
		}
		return out;
	};

	auto add_line = [&](const String &text, float x, float y, int size, const Color &c) {
		Label *l = memnew(Label);
		l->set_text(text);
		l->add_theme_font_size_override("font_size", size);
		l->add_theme_color_override("font_color", c);
		l->set_position(Vector2(x, y));
		add_child(l);
		_page_nodes.push_back(l);
	};

	Color head_c(1.0f, 0.85f, 0.5f);
	Color body_c(0.85f, 0.85f, 0.85f);
	Color dim_c(0.55f, 0.55f, 0.55f);

	add_line(LOC("— 炼体 —"), 70.0f, 60.0f, 10, head_c);
	Color body_line1_c = body_c;
	PackedStringArray body_lines = slot_text(GongfaSystem::SCHOOL_BODY, body_line1_c);
	float body_text_x = 70.0f;
	if (gf && !gf->get_slot(GongfaSystem::SCHOOL_BODY).empty()) {
		Ref<Texture2D> btex = _load_icon_tex("res://assets/textures/gongfas/gongfa_" + String(gf->get_slot(GongfaSystem::SCHOOL_BODY).id) + ".png");
		if (_make_icon_rect(this, _page_nodes, btex, Vector2(70.0f, 75.0f), Vector2(16.0f, 16.0f)))
			body_text_x = 90.0f;
	}
	for (int i = 0; i < body_lines.size(); i++) {
		add_line(body_lines[i], body_text_x, 76.0f + i * 14, 9, i == 0 ? body_line1_c : body_c);
	}
	add_line(LOC("— 练气 —"), 280.0f, 60.0f, 10, head_c);
	Color qi_line1_c = body_c;
	PackedStringArray qi_lines = slot_text(GongfaSystem::SCHOOL_QI, qi_line1_c);
	float qi_text_x = 280.0f;
	if (gf && !gf->get_slot(GongfaSystem::SCHOOL_QI).empty()) {
		Ref<Texture2D> qtex = _load_icon_tex("res://assets/textures/gongfas/gongfa_" + String(gf->get_slot(GongfaSystem::SCHOOL_QI).id) + ".png");
		if (_make_icon_rect(this, _page_nodes, qtex, Vector2(280.0f, 75.0f), Vector2(16.0f, 16.0f)))
			qi_text_x = 300.0f;
	}
	for (int i = 0; i < qi_lines.size(); i++) {
		add_line(qi_lines[i], qi_text_x, 76.0f + i * 14, 9, i == 0 ? qi_line1_c : body_c);
	}

	// 加成总览
	if (gf) {
		auto pct = [](float m) { return String::num((m - 1.0f) * 100.0f, 0) + LOC("%"); };
		add_line(LOC("加成总览:"), 70.0f, 130.0f, 9, head_c);
		add_line(LOC("生命 +") + pct(gf->get_hp_mult()) + LOC("   防御 +") + pct(gf->get_def_mult()) +
		         LOC("   物攻 +") + pct(gf->get_atk_mult()), 70.0f, 146.0f, 9, body_c);
		add_line(LOC("灵力 +") + pct(gf->get_mana_mult()) + LOC("   回灵 +") + pct(gf->get_regen_mult()) +
		         LOC("   法强 +") + pct(gf->get_spell_mult()) + LOC("   速度 +") + pct(gf->get_speed_mult()),
		         70.0f, 162.0f, 9, body_c);
	}

	add_line(LOC("最多同修一门炼体 + 一门练气；炼体行为（受击/近战击杀）主养炼体，"), 70.0f, 196.0f, 8, dim_c);
	add_line(LOC("练气行为（耗灵/施法）主养练气，副系亦得两成熟练。切换保留熟练。"), 70.0f, 210.0f, 8, dim_c);

	// ---- 元婴分叉：肉身成圣 / 元神修炼（合体「形神合一」汇合）----
	CultivationSystem *cs = _player ? _player->get_cultivation() : nullptr;
	if (cs && cs->get_realm_index() >= CultivationSystem::NASCENT_SOUL) {
		int bl = cs->get_path_body_level();
		int sl = cs->get_path_spirit_level();
		auto path_line = [&](const String &name, int lvl, float exp) -> String {
			if (lvl >= CultivationSystem::PATH_MAX_LEVEL) {
				return name + LOC(" 第") + String::num_int64(lvl) + LOC("/5 级  圆满");
			}
			float pct = exp / CultivationSystem::PATH_EXP_PER_LEVEL * 100.0f;
			// exp 含已升整级部分，取级内进度
			pct = Math::fmod(exp, CultivationSystem::PATH_EXP_PER_LEVEL) / CultivationSystem::PATH_EXP_PER_LEVEL * 100.0f;
			return name + LOC(" 第") + String::num_int64(lvl) + LOC("/5 级  ") + String::num(pct, 0) + LOC("%");
		};
		String head = cs->is_path_merged()
			? LOC("— 形神合一（分叉已汇合，双修同步）—")
			: LOC("— 元婴分叉 —");
		add_line(head, 70.0f, 226.0f, 10, head_c);
		add_line(path_line(LOC("肉身成圣"), bl, cs->get_path_body_exp()) +
		         LOC("  物攻/防御/生命 +") + String::num(bl * 3, 0) + LOC("%"),
		         70.0f, 240.0f, 9, body_c);
		add_line(path_line(LOC("元神修炼"), sl, cs->get_path_spirit_exp()) +
		         LOC("  法强/灵力 +") + String::num(sl * 3, 0) +
		         LOC("%  法则回复 +") + String::num(sl * 5, 0) + LOC("%"),
		         280.0f, 240.0f, 9, body_c);
		add_line(LOC("近战/受击养肉身（渡劫硬抗减伤 ") + String::num(bl * 8, 0) +
		         LOC("%），施法养元神（雷预警+风稳心）。合体弱侧补 80% 汇合。"),
		         70.0f, 254.0f, 8, dim_c);
	}
}

// ============================================================
// 技能页（槽位总览 + 主动装配交互 + 被动分区）
// ============================================================

Array GameMenu::_skill_active_knowns() const {
	Array out;
	SkillSystem *skills = _player ? _player->get_skills() : nullptr;
	if (!skills) return out;
	Array known = skills->get_known_list();
	for (int i = 0; i < known.size(); i++) {
		Dictionary k = known[i];
		if (int(k.get("type", -1)) != SkillSystem::TYPE_PASSIVE) {
			out.append(k);
		}
	}
	return out;
}

void GameMenu::_build_skill_page() {
	Label *title = memnew(Label);
	title->set_text(LOC("—— 技能 ——"));
	title->add_theme_font_size_override("font_size", 13);
	title->add_theme_color_override("font_color", Color(1.0f, 0.9f, 0.5f));
	title->set_position(Vector2(195, 32));
	add_child(title);
	_page_nodes.push_back(title);

	auto add_line = [&](const String &text, float x, float y, int size, const Color &c) {
		Label *l = memnew(Label);
		l->set_text(text);
		l->add_theme_font_size_override("font_size", size);
		l->add_theme_color_override("font_color", c);
		l->set_position(Vector2(x, y));
		add_child(l);
		_page_nodes.push_back(l);
	};

	Color head_c(1.0f, 0.85f, 0.5f);
	Color body_c(0.85f, 0.85f, 0.85f);
	Color dim_c(0.55f, 0.55f, 0.55f);
	Color sel_c(1.0f, 0.95f, 0.6f);
	Color ok_c(0.6f, 1.0f, 0.6f);
	Color bad_c(1.0f, 0.5f, 0.5f);

	SkillSystem *skills = _player ? _player->get_skills() : nullptr;

	// 槽位总览（QWERTY 上行 0..5 / ASDFGH 下行 6..11；按类型分两行展示）
	static const char *KEYS[SkillSystem::SLOT_COUNT] = { "Q", "W", "E", "R", "T", "Y", "A", "S", "D", "F", "G", "H" };
	// 每类列出其槽位：武技 Q/W/A/S、法术 E/R/D/F、神通 T/Y/G、仙法 H
	struct TypeGroup { const char *name; int slots[4]; int count; };
	static const TypeGroup GROUPS[4] = {
		{ "武技", { 0, 1, 6, 7 }, 4 },
		{ "法术", { 2, 3, 8, 9 }, 4 },
		{ "神通", { 4, 5, 10, -1 }, 3 },
		{ "仙法", { 11, -1, -1, -1 }, 1 },
	};
	for (int g = 0; g < 4; g++) {
		add_line(LOC("— ") + LOC(GROUPS[g].name) + LOC(" —"), 40.0f + g * 115.0f, 54.0f, 10, head_c);
		for (int k = 0; k < GROUPS[g].count; k++) {
			int slot = GROUPS[g].slots[k];
			String text = String("[") + KEYS[slot] + "] ";
			if (skills) {
				Dictionary info = skills->get_slot_info(slot);
				text += info.is_empty() ? LOC("（空）") : LOC(String(info.get("name", "")));
			} else {
				text += LOC("（空）");
			}
			add_line(text, 40.0f + g * 115.0f, 69.0f + k * 12, 9, body_c);
		}
	}

	// 主动技能格子列表（↑/↓ 行移，A/S/D/F/T/Y 装配到对应槽）
	add_line(LOC("已学主动:"), 40.0f, 100.0f, 9, head_c);
	Array actives = _skill_active_knowns();
	static const int GRID_COLS = 3;
	if (actives.is_empty()) {
		add_line(LOC("（尚未习得任何技能）"), 40.0f, 116.0f, 9, dim_c);
	} else {
		_skill_sel = CLAMP(_skill_sel, 0, (int)actives.size() - 1);

		// 选中项详情并入标题行右侧
		Dictionary selk = actives[_skill_sel];
		String detail = LOC(String(selk.get("name", ""))) + LOC(" ·") + String(selk.get("type_name", "")) +
			LOC(" ×") + String::num(float(selk.get("power", 1.0f)), 1) +
			LOC(" 冷却") + String::num(float(selk.get("cooldown", 0.0f)), 1) + LOC("s");
		float mana = float(selk.get("mana_cost", 0.0f));
		if (mana > 0.0f) detail += LOC(" 灵") + String::num_int64(int64_t(mana));
		float law = float(selk.get("law_cost", 0.0f));
		if (law > 0.0f) detail += LOC(" 法则") + String::num_int64(int64_t(law));
		add_line(detail, 110.0f, 100.0f, 9, sel_c);

		// 类型色：武技白/法术蓝/神通紫/仙法金
		auto type_color = [](int t) {
			switch (t) {
				case SkillSystem::TYPE_SPELL:    return Color(0.55f, 0.75f, 1.0f, 1.0f);
				case SkillSystem::TYPE_SHENTONG: return Color(0.85f, 0.6f, 1.0f, 1.0f);
				case SkillSystem::TYPE_XIANFA:   return Color(1.0f, 0.85f, 0.4f, 1.0f);
				default:                         return Color(0.9f, 0.9f, 0.9f, 1.0f);
			}
		};
		Array items;
		for (int i = 0; i < actives.size(); i++) {
			Dictionary k = actives[i];
			Dictionary cell;
			cell["text"] = LOC(String(k.get("name", "")));
			cell["color"] = type_color(int(k.get("type", 0)));
			String sid = String(k.get("id", ""));
			if (!sid.is_empty())
				cell["icon_path"] = "res://assets/textures/skills/skill_" + sid + ".png";
			items.push_back(cell);
		}
		GridList *grid = memnew(GridList);
		grid->set_position(Vector2(40, 114));
		grid->set_size(Vector2(400, 52)); // 2 行窗口，选中驱动滚动
		add_child(grid);
		grid->set_columns(GRID_COLS);
		grid->set_cell_size(Vector2(133, 26));
		grid->set_items(items);
		grid->set_selected(_skill_sel);
		_page_nodes.push_back(grid);
	}

	// 被动格子列表（学会即常驻，不占槽；数值走乘区）
	add_line(LOC("已悟被动:"), 40.0f, 172.0f, 9, head_c);
	static const char *PAS_NAMES[7] = { "", "攻击", "移速", "防御", "回灵", "飞速", "法则回复" };
	if (skills) {
		Array known = skills->get_known_list();
		Array pas_items;
		for (int i = 0; i < known.size(); i++) {
			Dictionary k = known[i];
			if (int(k.get("type", -1)) != SkillSystem::TYPE_PASSIVE) continue;
			int ps = CLAMP(int(k.get("passive_stat", 0)), 0, 6);
			int pct = int(Math::round(float(k.get("passive_value", 0.0f)) * 100.0f));
			Dictionary cell;
			cell["text"] = LOC(String(k.get("name", ""))) + LOC(" ") + LOC(PAS_NAMES[ps]) +
				LOC("+") + String::num_int64(pct) + LOC("%");
			cell["color"] = Color(0.7f, 0.9f, 0.7f, 1.0f);
			String sid = String(k.get("id", ""));
			if (!sid.is_empty())
				cell["icon_path"] = "res://assets/textures/skills/skill_" + sid + ".png";
			pas_items.push_back(cell);
		}
		if (pas_items.is_empty()) {
			add_line(LOC("（尚未悟得被动）"), 40.0f, 188.0f, 9, dim_c);
		} else {
			GridList *pas_grid = memnew(GridList);
			pas_grid->set_position(Vector2(40, 186));
			pas_grid->set_size(Vector2(400, 52)); // 2 行 × 3 列
			add_child(pas_grid);
			pas_grid->set_columns(3);
			pas_grid->set_cell_size(Vector2(133, 26));
			pas_grid->set_items(pas_items);
			pas_grid->set_active(false); // 只读：无选中高亮
			_page_nodes.push_back(pas_grid);
		}
	}

	// 装配结果提示 / 操作说明
	if (!_skill_msg.is_empty()) {
		bool ok = _skill_msg.contains(LOC("已装配"));
		add_line(_skill_msg, 40.0f, 248.0f, 9, ok ? ok_c : bad_c);
	} else {
		add_line(LOC("↑/↓ 选择主动技，按 QWERTY/ASDFGH 装入对应槽（类型须匹配）；B 键切法宝页。"), 40.0f, 248.0f, 8, dim_c);
	}
}

void GameMenu::_handle_skill_input() {
	SkillSystem *skills = _player ? _player->get_skills() : nullptr;
	if (!skills) return;
	Input *input = Input::get_singleton();
	Array actives = _skill_active_knowns();
	int count = actives.size();
	if (count == 0) return;
	_skill_sel = CLAMP(_skill_sel, 0, count - 1);
	static const int GRID_COLS = 3; // 与 _build_skill_page 一致
	if (input->is_action_just_pressed("up")) {
		_skill_sel = Math::max(0, _skill_sel - GRID_COLS);
		_rebuild_page();
	}
	if (input->is_action_just_pressed("down")) {
		_skill_sel = Math::min(count - 1, _skill_sel + GRID_COLS);
		_rebuild_page();
	}
	if (input->is_action_just_pressed("left")) {
		int row = _skill_sel / GRID_COLS;
		int col = Math::max(0, _skill_sel % GRID_COLS - 1);
		_skill_sel = Math::min(count - 1, row * GRID_COLS + col);
		_rebuild_page();
	}
	if (input->is_action_just_pressed("right")) {
		int row = _skill_sel / GRID_COLS;
		int col = Math::min(GRID_COLS - 1, _skill_sel % GRID_COLS + 1);
		_skill_sel = Math::min(count - 1, row * GRID_COLS + col);
		_rebuild_page();
	}
	// 按槽键装配当前选中技能（QWERTY 上行 0..5 + ASDFGH 下行 6..11，共 12 槽）
	static const char *SLOT_ACTIONS[12] = {
		"skill_q", "skill_w", "skill_e", "skill_r", "skill_t", "skill_y",
		"skill_a", "skill_s", "skill_d", "skill_f", "skill_g", "skill_h"
	};
	static const int SLOT_IDX[12] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11 };
	static const char *SLOT_KEYS[12] = { "Q", "W", "E", "R", "T", "Y", "A", "S", "D", "F", "G", "H" };
	for (int i = 0; i < 12; i++) {
		if (input->is_action_just_pressed(SLOT_ACTIONS[i])) {
			Dictionary k = actives[_skill_sel];
			StringName id = StringName(String(k.get("id", "")));
			if (skills->assign(SLOT_IDX[i], id)) {
				_skill_msg = LOC("已装配 [") + SLOT_KEYS[i] + LOC("] ") + LOC(String(k.get("name", "")));
			} else {
				_skill_msg = LOC(String(k.get("name", ""))) + LOC(" 是") + String(k.get("type_name", "")) +
					LOC("，与 [") + SLOT_KEYS[i] + LOC("] 槽类型不符");
			}
			_skill_msg_t = 2.5f;
			_rebuild_page();
			break;
		}
	}
}

// ============================================================
// 法宝页（本命 + 次要槽总览；已拥有法宝可选中，X 设本命 / A~H 装入对应槽）
// ============================================================

void GameMenu::_build_artifact_page() {
	Label *title = memnew(Label);
	title->set_text(LOC("—— 法宝 ——"));
	title->add_theme_font_size_override("font_size", 13);
	title->add_theme_color_override("font_color", Color(1.0f, 0.9f, 0.5f));
	title->set_position(Vector2(195, 36));
	add_child(title);
	_page_nodes.push_back(title);

	auto add_line = [&](const String &text, float x, float y, int size, const Color &c) {
		Label *l = memnew(Label);
		l->set_text(text);
		l->add_theme_font_size_override("font_size", size);
		l->add_theme_color_override("font_color", c);
		l->set_position(Vector2(x, y));
		add_child(l);
		_page_nodes.push_back(l);
	};

	Color head_c(1.0f, 0.85f, 0.5f);
	Color body_c(0.85f, 0.85f, 0.85f);
	Color dim_c(0.55f, 0.55f, 0.55f);
	Color sel_c(1.0f, 0.95f, 0.6f);
	Color ok_c(0.6f, 1.0f, 0.6f);
	Color bad_c(1.0f, 0.5f, 0.5f);
	Color benming_c(1.0f, 0.85f, 0.45f);

	ArtifactSystem *arts = _player ? _player->get_artifacts() : nullptr;
	int limit = arts ? arts->get_slot_limit() : 3;
	static const char *KEYS[ArtifactSystem::MAX_SLOTS] = { "A", "S", "D", "F", "G", "H" };

	// 槽位总览（3 列 × 2 行只读格：本命槽金色，锁定槽灰显）
	add_line(LOC("— 槽位（本命A + 次要S~H） —"), 40.0f, 54.0f, 9, head_c);
	{
		Array slot_items;
		for (int i = 0; i < ArtifactSystem::MAX_SLOTS; i++) {
			Dictionary cell;
			if (i >= limit) {
				cell["text"] = String("[") + KEYS[i] + LOC("] 飞升解锁");
				cell["dim"] = true;
			} else {
				Dictionary info = arts ? arts->get_slot_info(i) : Dictionary();
				if (info.is_empty()) {
					cell["text"] = String("[") + KEYS[i] + LOC("] （空）");
					cell["dim"] = true;
				} else {
					cell["text"] = String("[") + KEYS[i] + "] " + LOC(String(info.get("name", ""))) +
						LOC(" ×") + String::num(float(info.get("coeff", 1.0f)), 2);
					cell["color"] = i == 0 ? benming_c : body_c;
					String aid = String(info.get("id", ""));
					if (!aid.is_empty())
						cell["icon_path"] = "res://assets/textures/artifacts/artifact_" + aid + ".png";
				}
			}
			slot_items.push_back(cell);
		}
		GridList *slot_grid = memnew(GridList);
		slot_grid->set_position(Vector2(40, 66));
		slot_grid->set_size(Vector2(400, 52)); // 2 行 × 3 列
		add_child(slot_grid);
		slot_grid->set_columns(3);
		slot_grid->set_cell_size(Vector2(133, 26));
		slot_grid->set_items(slot_items);
		slot_grid->set_active(false); // 只读
		_page_nodes.push_back(slot_grid);
	}

	// 已拥有法宝（可选中列表：↑/↓←/→ 移动光标，X 设本命，A~H 装入对应槽）
	add_line(LOC("已拥有法宝:"), 40.0f, 124.0f, 9, head_c);
	Array owned = arts ? arts->get_owned_list() : Array();
	static const int GRID_COLS = 3;
	if (owned.is_empty()) {
		add_line(LOC("（尚未获得任何法宝；筑基赐飞剑，残篇类物品使用即得）"), 40.0f, 140.0f, 9, dim_c);
	} else {
		_artifact_sel = CLAMP(_artifact_sel, 0, (int)owned.size() - 1);

		// 选中项详情并入标题行右侧
		Dictionary selk = owned[_artifact_sel];
		StringName sel_id = StringName(String(selk.get("id", "")));
		String detail = LOC(String(selk.get("name", ""))) + LOC(" ·") + String(selk.get("kind_name", ""));
		if (arts) {
			const ArtifactSystem::Def *sdef = ArtifactSystem::find_def(sel_id);
			if (sdef) {
				if (sdef->kind == ArtifactSystem::KIND_ATTACK) {
					detail += LOC(" 祭出×") + String::num(sdef->power, 1) +
						LOC(" 灵") + String::num_int64(int64_t(sdef->mana_cost)) +
						LOC(" 冷却") + String::num(sdef->cooldown, 1) + LOC("s");
				} else {
					if (sdef->passive_def > 0.0f)
						detail += LOC(" 防+") + String::num_int64(int64_t(sdef->passive_def * 100.0f)) + LOC("%");
					if (sdef->passive_atk > 0.0f)
						detail += LOC(" 攻+") + String::num_int64(int64_t(sdef->passive_atk * 100.0f)) + LOC("%");
					if (sdef->resist_elem_pct > 0.0f) {
						static const char *ELEM_SHORT[8] = { "", "金", "木", "水", "火", "土", "雷", "风" };
						int el = CLAMP(int(sdef->resist_elem), 0, 7);
						detail += LOC(" ") + LOC(ELEM_SHORT[el]) + LOC("抗+") +
							String::num_int64(int64_t(sdef->resist_elem_pct * 100.0f)) + LOC("%");
					}
				}
			}
		}
		_make_icon_rect(this, _page_nodes,
				_load_icon_tex("res://assets/textures/artifacts/artifact_" + String(sel_id) + ".png"),
				Vector2(110.0f, 121.0f), Vector2(16.0f, 16.0f));
		add_line(detail, 130.0f, 124.0f, 9, sel_c);

		// 温养进度行（选中项）
		{
			String nurture_line = _artifact_nurture_line(arts, sel_id);
			if (!nurture_line.is_empty())
				add_line(nurture_line, 130.0f, 136.0f, 9, sel_c);
		}

		// 装配标记：本命=金「·本命」，次要槽=「·[S]」等
		Array items;
		for (int i = 0; i < owned.size(); i++) {
			Dictionary k = owned[i];
			StringName oid = StringName(String(k.get("id", "")));
			String txt = LOC(String(k.get("name", "")));
			if (arts) {
				for (int s = 0; s < limit; s++) {
					if (arts->get_slot_artifact(s) == oid) {
						txt += s == 0 ? LOC(" ·本命") : String(LOC(" ·[")) + KEYS[s] + "]";
						break;
					}
				}
			}
			Dictionary cell;
			cell["text"] = txt;
			cell["color"] = int(k.get("kind", 0)) == int(ArtifactSystem::KIND_ATTACK)
				? Color(0.9f, 0.9f, 0.9f, 1.0f) : Color(0.7f, 0.9f, 0.7f, 1.0f);
			String aid = String(oid);
			if (!aid.is_empty())
				cell["icon_path"] = "res://assets/textures/artifacts/artifact_" + aid + ".png";
			items.push_back(cell);
		}
		GridList *grid = memnew(GridList);
		grid->set_position(Vector2(40, 138));
		grid->set_size(Vector2(400, 52)); // 2 行窗口，选中驱动滚动
		add_child(grid);
		grid->set_columns(GRID_COLS);
		grid->set_cell_size(Vector2(133, 26));
		grid->set_items(items);
		grid->set_selected(_artifact_sel);
		_page_nodes.push_back(grid);
	}

	// 装配结果提示 / 操作说明
	if (!_artifact_msg.is_empty()) {
		bool ok = _artifact_msg.contains(LOC("已设")) || _artifact_msg.contains(LOC("已装配"));
		add_line(_artifact_msg, 40.0f, 206.0f, 9, ok ? ok_c : bad_c);
	} else {
		add_line(LOC("↑/↓←/→ 选法宝，X 设本命法宝，A/S/D/F/G/H 装入对应槽。"), 40.0f, 206.0f, 8, dim_c);
	}
	add_line(LOC("战斗中按 B 整页切换法宝页，A~H 即法宝快捷键；祭出复用技能管线，耗灵力。"), 40.0f, 232.0f, 8, dim_c);
	add_line(LOC("本命温养 120%→150%，渡劫觉醒 200% 并锁定；次要 100%→120%→150%。"), 40.0f, 246.0f, 8, dim_c);
}

// 温养进度行文案：各族法宝显示温养% + 当前倍率 + 距下一档所需值（本命另显觉醒状态）。
// 幅面固定（催熟/祭出等温养值变化只换文本不换行数，避免每帧重建抖动）。
String GameMenu::_artifact_nurture_line(ArtifactSystem *p_arts, const StringName &p_id) {
	if (!p_arts) return String();
	Dictionary prog = p_arts->get_nurture_progress(p_id);
	int stage = int(prog.get("stage", 0));
	bool benming = bool(prog.get("is_benming", false));
	bool awakened = bool(prog.get("awakened", false));
	float nurture = float(prog.get("nurture", 0.0f));
	float coeff = float(prog.get("coeff", 1.0f));
	float next = float(prog.get("next_need", 0.0f));

	String line = LOC("温养 ") + String::num(nurture, 0) + LOC(" ·×") + String::num(coeff, 2);
	if (benming && awakened) {
		line += LOC("  ｜ 已觉醒 ×2.00 锁定");
	} else if (stage >= 2) {
		line += LOC("  ｜ 已圆满");
	} else if (stage == 1) {
		line += benming
			? LOC("  ｜ 圆满待渡劫觉醒 ×2.00")
			: LOC("  ｜ 圆满 ×1.50");
	} else {
		line += LOC("  ｜ 距 ×1.20 还差 ") + String::num(next, 0);
	}
	return line;
}

void GameMenu::_handle_artifact_input() {
	ArtifactSystem *arts = _player ? _player->get_artifacts() : nullptr;
	if (!arts) return;
	Input *input = Input::get_singleton();
	Array owned = arts->get_owned_list();
	int count = owned.size();
	if (count == 0) return;
	_artifact_sel = CLAMP(_artifact_sel, 0, count - 1);
	static const int GRID_COLS = 3; // 与 _build_artifact_page 一致
	if (input->is_action_just_pressed("up")) {
		_artifact_sel = Math::max(0, _artifact_sel - GRID_COLS);
		_rebuild_page();
	}
	if (input->is_action_just_pressed("down")) {
		_artifact_sel = Math::min(count - 1, _artifact_sel + GRID_COLS);
		_rebuild_page();
	}
	if (input->is_action_just_pressed("left")) {
		int row = _artifact_sel / GRID_COLS;
		int col = Math::max(0, _artifact_sel % GRID_COLS - 1);
		_artifact_sel = Math::min(count - 1, row * GRID_COLS + col);
		_rebuild_page();
	}
	if (input->is_action_just_pressed("right")) {
		int row = _artifact_sel / GRID_COLS;
		int col = Math::min(GRID_COLS - 1, _artifact_sel % GRID_COLS + 1);
		_artifact_sel = Math::min(count - 1, row * GRID_COLS + col);
		_rebuild_page();
	}

	Dictionary k = owned[_artifact_sel];
	StringName id = StringName(String(k.get("id", "")));
	String kname = LOC(String(k.get("name", "")));
	int limit = arts->get_slot_limit();
	static const char *KEYS[ArtifactSystem::MAX_SLOTS] = { "A", "S", "D", "F", "G", "H" };

	// X：设本命法宝（觉醒锁定后拒绝；换本命会重置温养）
	if (input->is_action_just_pressed("interact")) {
		StringName cur = arts->get_slot_artifact(0);
		if (cur == id) {
			_artifact_msg = kname + LOC(" 已是本命法宝");
		} else if (_player && _player->is_benming_awakened()) {
			_artifact_msg = LOC("本命已锁定（渡劫觉醒后不可更换）");
		} else if (arts->equip(0, id) && arts->get_slot_artifact(0) == id) {
			_artifact_msg = LOC("已设本命法宝 ") + kname;
		} else {
			_artifact_msg = LOC("本命设定失败");
		}
		_artifact_msg_t = 2.5f;
		_rebuild_page();
		return;
	}

	// A~H：装入对应法宝槽（A=本命槽同 X 规则；次要槽越限提示飞升解锁）
	static const char *SLOT_ACTIONS[6] = { "skill_a", "skill_s", "skill_d", "skill_f", "skill_g", "skill_h" };
	for (int i = 0; i < 6; i++) {
		if (!input->is_action_just_pressed(SLOT_ACTIONS[i])) continue;
		if (i >= limit) {
			_artifact_msg = LOC("[") + KEYS[i] + LOC("] 槽飞升后解锁");
		} else if (i == 0) {
			StringName cur = arts->get_slot_artifact(0);
			if (cur == id) {
				_artifact_msg = kname + LOC(" 已是本命法宝");
			} else if (_player && _player->is_benming_awakened()) {
				_artifact_msg = LOC("本命已锁定（渡劫觉醒后不可更换）");
			} else if (arts->equip(0, id) && arts->get_slot_artifact(0) == id) {
				_artifact_msg = LOC("已设本命法宝 ") + kname;
			} else {
				_artifact_msg = LOC("本命设定失败");
			}
		} else if (arts->equip(i, id)) {
			_artifact_msg = LOC("已装配 [") + KEYS[i] + LOC("] ") + kname;
		} else {
			_artifact_msg = LOC("装配失败");
		}
		_artifact_msg_t = 2.5f;
		_rebuild_page();
		break;
	}
}

// ============================================================
// 宗门页（design/sect-pressure.md：未入门=四宗列表拜师；已入门=信息总览+叛门）
// ============================================================

void GameMenu::_build_sect_page() {
	auto add_line = [&](const String &text, float x, float y, int size, const Color &c) {
		Label *l = memnew(Label);
		l->set_text(text);
		l->add_theme_font_size_override("font_size", size);
		l->add_theme_color_override("font_color", c);
		l->set_position(Vector2(x, y));
		add_child(l);
		_page_nodes.push_back(l);
	};

	Color head_c(1.0f, 0.85f, 0.5f);
	Color body_c(0.85f, 0.85f, 0.85f);
	Color dim_c(0.5f, 0.5f, 0.5f);
	Color sel_c(1.0f, 0.95f, 0.6f);
	Color ok_c(0.6f, 1.0f, 0.6f);
	Color bad_c(1.0f, 0.5f, 0.5f);

	Label *title = memnew(Label);
	title->set_text(LOC("—— 宗门 ——"));
	title->add_theme_font_size_override("font_size", 13);
	title->add_theme_color_override("font_color", Color(1.0f, 0.9f, 0.5f));
	title->set_position(Vector2(195, 32));
	add_child(title);
	_page_nodes.push_back(title);

	SectSystem *sect = _player ? _player->get_sect_system() : nullptr;
	auto pct = [](float m) { return String::num((m - 1.0f) * 100.0f, 0) + LOC("%"); };

	if (sect && sect->in_sect()) {
		// 已入门：信息总览
		Dictionary info = sect->get_sect_info();
		_make_icon_rect(this, _page_nodes,
				_load_icon_tex("res://assets/textures/sects/sect_" + String(info.get("id", "")) + ".png"),
				Vector2(42.0f, 56.0f), Vector2(24.0f, 24.0f));
		add_line(String(info["name"]) + LOC("  ") + String(info["rank_name"]), 70.0f, 58.0f, 11, head_c);
		add_line(String(info["desc"]), 70.0f, 76.0f, 8, dim_c);
		int contrib = info["contribution"];
		int next = info["next_rank_cost"];
		String prog = LOC("贡献 ") + String::num_int64(contrib);
		prog += next >= 0 ? LOC(" / 晋阶需 ") + String::num_int64(next) : LOC("（已至真传）");
		add_line(prog, 70.0f, 92.0f, 9, body_c);

		add_line(LOC("宗门加成:"), 70.0f, 116.0f, 9, head_c);
		PackedStringArray bonus;
		if (sect->get_atk_mult() > 1.0f) bonus.append(LOC("攻击+") + pct(sect->get_atk_mult()));
		if (sect->get_mana_mult() > 1.0f) bonus.append(LOC("灵力+") + pct(sect->get_mana_mult()));
		if (sect->get_regen_mult() > 1.0f) bonus.append(LOC("回灵+") + pct(sect->get_regen_mult()));
		if (sect->get_hp_mult() > 1.0f) bonus.append(LOC("生命+") + pct(sect->get_hp_mult()));
		if (sect->get_def_mult() > 1.0f) bonus.append(LOC("防御+") + pct(sect->get_def_mult()));
		if (sect->get_kill_xp_mult() > 1.0f) bonus.append(LOC("击杀修为+") + pct(sect->get_kill_xp_mult()));
		add_line(bonus.is_empty() ? LOC("（无）") : String("  ").join(bonus), 70.0f, 132.0f, 9, body_c);

		const SectSystem::Def *def = SectSystem::find_def(sect->get_sect_id());
		if (def) {
			add_line(LOC("入门已授专属技（见技能页，可自由装配）"), 70.0f, 156.0f, 8, dim_c);
		}
		add_line(LOC("击杀 +1 贡献，Boss +10；内门 100 / 真传 300。"), 70.0f, 196.0f, 8, dim_c);
		add_line(LOC("叛门贡献清零，已学技能保留（逐出师门不夺修为）。"), 70.0f, 210.0f, 8, dim_c);
		if (!_sect_msg.is_empty()) {
			add_line(_sect_msg, 70.0f, 236.0f, 9, bad_c);
		} else {
			add_line(LOC("按 X 叛出师门"), 70.0f, 236.0f, 9, bad_c);
		}
	} else {
		// 未入门：四宗列表
		add_line(LOC("散修 · 无门无派"), 70.0f, 54.0f, 10, dim_c);
		Array list = sect ? sect->get_sect_list() : Array();
		_sect_sel = CLAMP(_sect_sel, 0, (int)list.size() - 1);
		static const char *BONUS_LINE[4] = {
			"攻 +6/10/15% ｜ 专属：万剑归宗（武技）",
			"灵力+10/16/24% 回灵+10/15/22% ｜ 专属：太清神光（法术）",
			"生命+8/12/18% 防+4/6/10% ｜ 专属：玄龟护体（法术）",
			"击杀修为+15/25/40% 攻+3/5/8% ｜ 专属：血影斩（武技）",
		};
		for (int i = 0; i < list.size(); i++) {
			Dictionary c = list[i];
			bool is_sel = (i == _sect_sel);
			float y = 76.0f + i * 34;
			_make_icon_rect(this, _page_nodes,
					_load_icon_tex("res://assets/textures/sects/sect_" + String(c.get("id", "")) + ".png"),
					Vector2(42.0f, y), Vector2(24.0f, 24.0f));
			add_line((is_sel ? LOC("▶ ") : LOC("  ")) + String(c["name"]), 70.0f, y, 10, is_sel ? sel_c : body_c);
			add_line(LOC("    ") + String(c["desc"]) + LOC("  ") + LOC(BONUS_LINE[i]), 70.0f, y + 14, 8, dim_c);
		}
		if (!_sect_msg.is_empty()) {
			bool ok = _sect_msg.contains(LOC("拜入"));
			add_line(_sect_msg, 70.0f, 240.0f, 9, ok ? ok_c : bad_c);
		} else {
			add_line(LOC("炼气起可拜师。加成随职位升：外门→内门(100)→真传(300)。"), 70.0f, 240.0f, 8, dim_c);
		}
	}
}

void GameMenu::_handle_sect_input() {
	SectSystem *sect = _player ? _player->get_sect_system() : nullptr;
	if (!sect) return;
	Input *input = Input::get_singleton();
	if (sect->in_sect()) {
		if (input->is_action_just_pressed("interact")) {
			String name = LOC(String(sect->get_sect_info().get("name", "")));
			_player->leave_sect();
			_sect_msg = LOC("已叛出") + name;
			_sect_msg_t = 2.5f;
			_rebuild_page();
		}
		return;
	}
	Array list = sect->get_sect_list();
	int count = list.size();
	if (count == 0) return;
	_sect_sel = CLAMP(_sect_sel, 0, count - 1);
	if (input->is_action_just_pressed("up")) {
		_sect_sel = (_sect_sel - 1 + count) % count;
		_rebuild_page();
	}
	if (input->is_action_just_pressed("down")) {
		_sect_sel = (_sect_sel + 1) % count;
		_rebuild_page();
	}
	if (input->is_action_just_pressed("interact")) {
		Dictionary c = list[_sect_sel];
		StringName id = StringName(String(c["id"]));
		if (_player->join_sect(id)) {
			_sect_msg = LOC("已拜入") + String(c["name"]);
		} else {
			_sect_msg = LOC("炼气期方可拜师");
		}
		_sect_msg_t = 2.5f;
		_rebuild_page();
	}
}

// ============================================================
// 云游图页（design/world-map.md 四）：可视化世界地图——四大部洲按地理方位落位 +
// 云海航线点线 + 天界浮空；▲选中/【当前】/未解锁灰显 + 门槛随节点展示，底部详情栏。
// 文本约定（test_travel.gd 断言依赖）：标题「—— 云游图 ——」；节点名行含 ▶ 前缀（选中）/
// 【当前】/未解锁 字样；锁定节点附属行以「条件：」开头；除节点名外任何文案不得含
// 「未解锁」（页内计数 == 锁定洲数）。
// ============================================================

void GameMenu::_build_travel_page() {
	auto add_line = [&](const String &text, float x, float y, int size, const Color &c) {
		Label *l = memnew(Label);
		l->set_text(text);
		l->add_theme_font_size_override("font_size", size);
		l->add_theme_color_override("font_color", c);
		l->set_position(Vector2(x, y));
		add_child(l);
		_page_nodes.push_back(l);
	};
	// 近似宽度（CJK 全角≈字号，ASCII≈0.55×）——仅用于居中摆放
	auto text_w = [](const String &s, int size) -> float {
		float w = 0;
		for (int i = 0; i < s.length(); i++) {
			uint32_t ch = (uint32_t)s[i];
			bool wide = ch >= 0x2E80 || ch == 0x25B6;
			w += wide ? size : size * 0.55f;
		}
		return w;
	};
	auto add_rect = [&](float x, float y, float w, float h, const Color &c) {
		ColorRect *r = memnew(ColorRect);
		r->set_position(Vector2(x, y));
		r->set_size(Vector2(w, h));
		r->set_color(c);
		add_child(r);
		_page_nodes.push_back(r);
	};
	// 有机岛屿形色块（固定抖动表，10 边形；size = 外接矩形）
	auto add_blob = [&](Vector2 center, Vector2 size, const Color &c) {
		Polygon2D *p = memnew(Polygon2D);
		static const float jit[10] = { 1.0f, 0.84f, 0.96f, 0.8f, 0.98f, 0.86f, 0.92f, 0.8f, 1.0f, 0.88f };
		PackedVector2Array pts;
		for (int i = 0; i < 10; i++) {
			float a = godot::Math::TAU * i / 10.0f;
			pts.push_back(Vector2(Math::cos(a) * size.x * 0.5f * jit[i],
					Math::sin(a) * size.y * 0.5f * jit[(i + 5) % 10]));
		}
		p->set_polygon(pts);
		p->set_color(c);
		p->set_position(center);
		add_child(p);
		_page_nodes.push_back(p);
	};
	// 云海航线：两节点间铺点（离节点 26px 内不铺，留出洲岸）
	auto add_route = [&](Vector2 a, Vector2 b, const Color &c) {
		Vector2 ab = b - a;
		float len = ab.length();
		if (len < 1.0f) return;
		Vector2 dir = ab / len;
		int n = (int)(len / 14.0f);
		for (int i = 1; i < n; i++) {
			Vector2 p = a + dir * (i * 14.0f);
			if ((p - a).length() < 26.0f || (p - b).length() < 26.0f) continue;
			add_rect(p.x - 2, p.y - 2, 4, 4, c);
		}
	};

	Color sel_c(1.0f, 0.92f, 0.5f);
	Color cur_c(0.55f, 0.95f, 0.55f);
	Color body_c(0.88f, 0.88f, 0.88f);
	Color dim_c(0.5f, 0.5f, 0.5f);
	Color lock_c(0.72f, 0.72f, 0.8f);
	Color ok_c(0.6f, 1.0f, 0.6f);
	Color bad_c(1.0f, 0.5f, 0.5f);
	Color route_c(0.78f, 0.87f, 1.0f, 0.4f);

	Label *title = memnew(Label);
	title->set_text(LOC("—— 云游图 ——"));
	title->add_theme_font_size_override("font_size", 13);
	title->add_theme_color_override("font_color", Color(1.0f, 0.9f, 0.5f));
	title->set_position(Vector2(185, 26));
	add_child(title);
	_page_nodes.push_back(title);

	if (!_continent_mgr) {
		add_line(LOC("（云路未通）"), 70.0f, 60.0f, 9, dim_c);
		return;
	}

	// ---- 洲节点版式（地理方位：东胜居东、西牛居西、南赡居南、北俱居北，天界浮空九霄）----
	struct NodeLayout {
		const char *id;
		Vector2 pos;
		Vector2 size;
		Color base;
	};
	static const NodeLayout LAYOUTS[] = {
		{ "tianjie",   Vector2(240, 64),  Vector2(66, 26),  Color(0.95f, 0.84f, 0.45f) }, // 天界·金
		{ "beijulu",   Vector2(288, 106), Vector2(96, 34),  Color(0.55f, 0.78f, 0.95f) }, // 北俱芦洲·冰蓝
		{ "xiniuhe",   Vector2(104, 132), Vector2(96, 34),  Color(0.95f, 0.62f, 0.45f) }, // 西牛贺洲·赤土
		{ "dongsheng", Vector2(376, 148), Vector2(96, 34),  Color(0.55f, 0.85f, 0.6f) },  // 东胜神洲·青
		{ "nanzhanbu", Vector2(240, 178), Vector2(96, 34),  Color(0.9f, 0.85f, 0.55f) },  // 南赡部洲·黄土
		{ "penglai", Vector2(398, 78), Vector2(80, 30), Color(0.45f, 0.88f, 0.82f) }, // 蓬莱仙岛
		{ "youming_xuehai", Vector2(106, 186), Vector2(96, 30), Color(0.85f, 0.3f, 0.4f) }, // 幽冥血海
	};

	// ---- 底图：东海云海 + 天界云带 ----
	add_rect(16, 44, 448, 172, Color(0.1f, 0.17f, 0.3f, 0.45f));
	add_rect(48, 82, 384, 10, Color(1, 1, 1, 0.05f));
	add_rect(90, 88, 300, 7, Color(1, 1, 1, 0.05f));

	// ---- 云海航线（四洲环渡）+ 北俱南天门登天路 ----
	add_route(Vector2(376, 148), Vector2(288, 106), route_c);
	add_route(Vector2(288, 106), Vector2(104, 132), route_c);
	add_route(Vector2(104, 132), Vector2(240, 178), route_c);
	add_route(Vector2(240, 178), Vector2(376, 148), route_c);
	add_route(Vector2(288, 106), Vector2(240, 64), Color(0.8f, 0.8f, 0.85f, 0.3f)); // 登天虚线
	add_route(Vector2(376, 148), Vector2(398, 78), route_c);
	add_route(Vector2(240, 178), Vector2(106, 186), route_c);

	Array list = _continent_mgr->get_continent_list();
	_travel_sel = CLAMP(_travel_sel, 0, (int)list.size() - 1);

	// 两遍绘制：先岛体（描边环→岛影→岛体），后全部文字（门槛/洲名不被后画岛体压住）
	struct NodeDraw {
		String name_txt, gate_txt;
		Color name_c;
		Vector2 pos, size;
		bool locked;
	};
	std::vector<NodeDraw> draws;
	for (int i = 0; i < list.size(); i++) {
		Dictionary c = list[i];
		String id = c["id"];
		String name = c["name"];
		bool unlocked = c["unlocked"];
		bool current = c["current"];
		bool is_sel = (i == _travel_sel);

		// 版式查表；未收录 id 兜底横排（防未来新增洲越界）
		Vector2 pos(80 + i * 80, 120);
		Vector2 size(80, 30);
		Color base(0.6f, 0.7f, 0.7f);
		for (const NodeLayout &nl : LAYOUTS) {
			if (id == nl.id) {
				pos = nl.pos;
				size = nl.size;
				base = nl.base;
				break;
			}
		}
		Color fill = unlocked ? base : base.lerp(Color(0.32f, 0.32f, 0.36f), 0.75f);

		// 选中/当前描边环（大 blob 垫底成边框）：选中金在最外，当前绿在其内
		if (current)
			add_blob(pos, size + Vector2(13, 11), Color(cur_c.r, cur_c.g, cur_c.b, 0.9f));
		if (is_sel)
			add_blob(pos, size + Vector2(26, 21), Color(sel_c.r, sel_c.g, sel_c.b, 0.9f));
		// 岛影 + 岛体
		add_blob(pos + Vector2(0, 3), size, Color(0, 0, 0, 0.25f));
		add_blob(pos, size, fill);

		NodeDraw nd;
		nd.name_txt = (is_sel ? LOC("▶ ") : String()) + name;
		if (current) nd.name_txt += LOC("【当前】");
		if (!unlocked) nd.name_txt += LOC(" 未解锁");
		nd.name_c = is_sel ? sel_c : (current ? cur_c : (unlocked ? body_c : lock_c));
		nd.gate_txt = unlocked ? String() : LOC("条件：") + String(c["gate"]);
		nd.pos = pos;
		nd.size = size;
		nd.locked = !unlocked;
		draws.push_back(nd);
	}
	for (const NodeDraw &nd : draws) {
		float nw = text_w(nd.name_txt, 9);
		// 洲名暗底垫：与岛体/描边环分隔，保证灰字锁定态可读
		add_rect(nd.pos.x - nw * 0.5f - 3, nd.pos.y - 8, nw + 6, 15, Color(0, 0, 0, 0.45f));
		add_line(nd.name_txt, nd.pos.x - nw * 0.5f, nd.pos.y - 6, 9, nd.name_c);
		// 锁定洲：岛下门槛行（页内「条件：」唯一来源）
		if (nd.locked) {
			float gw = text_w(nd.gate_txt, 7);
			add_line(nd.gate_txt, nd.pos.x - gw * 0.5f, nd.pos.y + nd.size.y * 0.5f + 2, 7, Color(0.75f, 0.75f, 0.82f));
		}
	}

	// ---- 底部详情栏（当前选中洲）----
	Dictionary sel = list[_travel_sel];
	add_line(String(sel["name"]), 70.0f, 216.0f, 10, sel_c);
	add_line(String(sel["desc"]), 70.0f, 231.0f, 8, body_c);
	String state;
	if (bool(sel["current"])) state = LOC("当前所在洲");
	else if (bool(sel["unlocked"])) state = LOC("已解锁 · X 前往");
	else state = LOC("境界门槛：") + String(sel["gate"]);
	add_line(state, 280.0f, 231.0f, 8, bool(sel["current"]) ? cur_c : (bool(sel["unlocked"]) ? ok_c : lock_c));
	add_line(LOC("↑↓←→ 选择  X 前往"), 350.0f, 216.0f, 8, dim_c);

	// 云游结果提示 / 说明
	if (!_travel_msg.is_empty()) {
		bool ok = _travel_msg.contains(LOC("已在此洲"));
		add_line(_travel_msg, 70.0f, 250.0f, 9, ok ? ok_c : bad_c);
	} else {
		add_line(LOC("四大部洲，云游四方。境界不足者，云海难渡。"), 70.0f, 250.0f, 8, dim_c);
	}
}

void GameMenu::_handle_travel_input() {
	if (!_continent_mgr) return;
	Input *input = Input::get_singleton();
	Array list = _continent_mgr->get_continent_list();
	int count = list.size();
	if (count == 0) return;
	_travel_sel = CLAMP(_travel_sel, 0, count - 1);
	if (input->is_action_just_pressed("up") || input->is_action_just_pressed("left")) {
		_travel_sel = (_travel_sel - 1 + count) % count;
		_rebuild_page();
	}
	if (input->is_action_just_pressed("down") || input->is_action_just_pressed("right")) {
		_travel_sel = (_travel_sel + 1) % count;
		_rebuild_page();
	}
	if (input->is_action_just_pressed("interact")) {
		Dictionary c = list[_travel_sel];
		String id = c["id"];
		if (bool(c["current"])) {
			_travel_msg = LOC("已在此洲");
			_travel_msg_t = 2.0f;
			_rebuild_page();
		} else if (_continent_mgr->can_travel(id)) {
			// 先关菜单还原暂停，再切场景（本节点随场景释放）
			_close_menu();
			_continent_mgr->travel_to(id);
		} else {
			_travel_msg = String(c["name"]) + LOC(" 未解锁：") + String(c["gate"]);
			_travel_msg_t = 2.5f;
			_rebuild_page();
		}
	}
}

// ============================================================
// 设置页
// ============================================================

// ============================================================
// 熔炼炉页（design：左侧侧边栏 4 子页 + 右侧主区域）
// 子页 0=炼丹 1=装备铸造 2=法宝铸造 3=装备强化
// ============================================================

// ------------------------------------------------------------
// 熔炼数据（data/smithing.json 优先 + 硬编码兜底）
// AffixDatabase/ArtifactSystem 直读模式，不走 DataLoader：
//   equip_cast/artifact_cast 数组按 result_id 同键覆盖、新键追加；
//   enhance 对象逐字段覆盖（当前实现每级费用固定，字段即费用锚点）。
// id 一律 ASCII；name 为 UTF-8 中文，std::string 自持有（无 c_str 悬垂）。
// ------------------------------------------------------------

// 铸造配方（装备/法宝同构）：产物 + 两种材料
struct SmithCastRecipe {
	std::string result_id, result_name;
	std::string mat1_id, mat1_name;
	int mat1_qty = 0;
	std::string mat2_id, mat2_name;
	int mat2_qty = 0;
};

// 装备强化参数（原硬编码：5 中品灵石 + 1 玄冰髓 → 攻/防 +1，上限 +10）
struct SmithEnhanceDefs {
	int max_bonus = 10;         // 强化上限（extra_atk+extra_def 合计）
	int atk_per_upgrade = 1;    // 每次强化攻击加成
	int def_per_upgrade = 1;    // 每次强化防御加成
	int cost_currency_tier = CurrencySystem::TIER_MID; // 灵石档位
	int cost_currency_qty = 5;  // 灵石数量（按档位折算下品价值）
	std::string cost_currency_name = "中品灵石"; // 档位显示名（UTF-8 字节自持有）
	std::string cost_item_id = "xuan_bing_sui";
	std::string cost_item_name = "玄冰髓";
	int cost_item_qty = 1;
};

struct SmithData {
	std::vector<SmithCastRecipe> equip_cast;
	std::vector<SmithCastRecipe> artifact_cast;
	SmithEnhanceDefs enhance;
	bool loaded = false;
};

static void _smith_get_str(const Dictionary &p_d, const char *p_key, std::string &p_out) {
	if (!p_d.has(p_key))
		return;
	String s = String(p_d[p_key]);
	CharString u8 = s.utf8();
	if (u8.get_data())
		p_out = u8.get_data();
}

static void _smith_get_int(const Dictionary &p_d, const char *p_key, int &p_out) {
	if (p_d.has(p_key))
		p_out = int(p_d[p_key]);
}

// 灵石档位字符串 → 枚举值（JSON 用枚举名，如 "TIER_MID"）
static bool _smith_tier_from_str(const String &p_s, int &p_out) {
	if (p_s == "TIER_LOW") { p_out = CurrencySystem::TIER_LOW; return true; }
	if (p_s == "TIER_MID") { p_out = CurrencySystem::TIER_MID; return true; }
	if (p_s == "TIER_HIGH") { p_out = CurrencySystem::TIER_HIGH; return true; }
	if (p_s == "TIER_PEAK") { p_out = CurrencySystem::TIER_PEAK; return true; }
	return false;
}

// 硬编码兜底全表（原 RECIPES 逐字保留；JSON 缺失/缺条目时生效）
static void _smith_load_hardcoded(SmithData &p_d) {
	// 装备铸造配方：{result_id, result_name, mat1_id, mat1_name, mat1_qty, mat2_id, mat2_name, mat2_qty}
	p_d.equip_cast.reserve(16); // reserve 防重分配
	p_d.equip_cast.push_back({ "iron_sword", "铁剑", "zhi_xue_cao", "止血草", 3, "ju_ling_cao", "聚灵草", 2 });
	p_d.equip_cast.push_back({ "protect_robe", "护体法衣", "bing_xin_lian", "冰心莲", 2, "chi_yan_hua", "赤焰花", 2 });
	p_d.equip_cast.push_back({ "qing_feng_gu_jian", "青锋古剑", "long_gu", "龙骨", 2, "xuan_bing_sui", "玄冰髓", 1 });
	p_d.equip_cast.push_back({ "bi_shui_zhu", "避水珠", "xuan_bing_shen", "玄冰参", 3, "long_gu", "龙骨", 2 });
	p_d.equip_cast.push_back({ "she_li_zi", "舍利子", "jin_gang_teng", "金刚藤", 3, "xuan_bing_sui", "玄冰髓", 1 });

	// 法宝铸造配方（同构）
	p_d.artifact_cast.reserve(16);
	p_d.artifact_cast.push_back({ "fei_jian", "飞剑", "iron_sword", "铁剑", 1, "zhi_xue_cao", "止血草", 5 });
	p_d.artifact_cast.push_back({ "zhao_yao_hu", "照妖葫", "long_gu", "龙骨", 2, "xuan_bing_sui", "玄冰髓", 2 });
	p_d.artifact_cast.push_back({ "xuan_tie_ta", "玄铁塔", "xuan_bing_shen", "玄冰参", 3, "jin_gang_teng", "金刚藤", 3 });

	// 强化参数即 SmithEnhanceDefs 成员默认值（原硬编码数值逐字）
}

static void _smith_apply_cast_json(const Array &p_arr, std::vector<SmithCastRecipe> &p_out) {
	p_out.reserve(p_out.size() + size_t(p_arr.size())); // 防重分配
	for (int i = 0; i < p_arr.size(); i++) {
		if (p_arr[i].get_type() != Variant::DICTIONARY)
			continue;
		Dictionary e = p_arr[i];
		if (!e.has("result_id"))
			continue;
		String rid = String(e["result_id"]);
		CharString rid_u8 = rid.utf8();
		std::string rid_s = rid_u8.get_data() ? std::string(rid_u8.get_data()) : std::string();
		SmithCastRecipe *r = nullptr;
		for (SmithCastRecipe &x : p_out) {
			if (x.result_id == rid_s) {
				r = &x;
				break;
			}
		}
		if (!r) {
			p_out.push_back(SmithCastRecipe());
			r = &p_out.back();
			r->result_id = rid_s;
			r->result_name = rid_s; // 新条目无名：以 id 兜底显示
		}
		_smith_get_str(e, "result_name", r->result_name);
		_smith_get_str(e, "mat1_id", r->mat1_id);
		_smith_get_str(e, "mat1_name", r->mat1_name);
		_smith_get_int(e, "mat1_qty", r->mat1_qty);
		_smith_get_str(e, "mat2_id", r->mat2_id);
		_smith_get_str(e, "mat2_name", r->mat2_name);
		_smith_get_int(e, "mat2_qty", r->mat2_qty);
	}
}

static void _smith_apply_json(SmithData &p_d) {
	const String path = TXT("res://data/smithing.json");
	if (!FileAccess::file_exists(path))
		return;
	String raw = FileAccess::get_file_as_string(path);
	Variant parsed = JSON::parse_string(raw);
	if (parsed.get_type() != Variant::DICTIONARY) {
		UtilityFunctions::printerr(TXT("Smithing: smithing.json 顶层须为对象"));
		return;
	}
	Dictionary root = parsed;
	if (root.has("equip_cast")) {
		if (root["equip_cast"].get_type() == Variant::ARRAY)
			_smith_apply_cast_json(Array(root["equip_cast"]), p_d.equip_cast);
		else
			UtilityFunctions::printerr(TXT("Smithing: smithing.json equip_cast 须为数组"));
	}
	if (root.has("artifact_cast")) {
		if (root["artifact_cast"].get_type() == Variant::ARRAY)
			_smith_apply_cast_json(Array(root["artifact_cast"]), p_d.artifact_cast);
		else
			UtilityFunctions::printerr(TXT("Smithing: smithing.json artifact_cast 须为数组"));
	}
	if (root.has("enhance")) {
		if (root["enhance"].get_type() != Variant::DICTIONARY) {
			UtilityFunctions::printerr(TXT("Smithing: smithing.json enhance 须为对象"));
		} else {
			Dictionary e = root["enhance"];
			_smith_get_int(e, "max_bonus", p_d.enhance.max_bonus);
			_smith_get_int(e, "atk_per_upgrade", p_d.enhance.atk_per_upgrade);
			_smith_get_int(e, "def_per_upgrade", p_d.enhance.def_per_upgrade);
			if (e.has("cost_currency_tier")) {
				int t = 0;
				if (_smith_tier_from_str(String(e["cost_currency_tier"]), t))
					p_d.enhance.cost_currency_tier = t;
				else
					UtilityFunctions::printerr(TXT("Smithing: smithing.json 未知 cost_currency_tier: ") + String(e["cost_currency_tier"]));
			}
			_smith_get_int(e, "cost_currency_qty", p_d.enhance.cost_currency_qty);
			_smith_get_str(e, "cost_currency_name", p_d.enhance.cost_currency_name);
			_smith_get_str(e, "cost_item_id", p_d.enhance.cost_item_id);
			_smith_get_str(e, "cost_item_name", p_d.enhance.cost_item_name);
			_smith_get_int(e, "cost_item_qty", p_d.enhance.cost_item_qty);
		}
	}
}

// 熔炼数据唯一入口（惰性一次：硬编码兜底全表 → JSON 覆盖/追加）。
// 函数局部 static：构造必在运行时首次调用，无静态初始化顺序问题；
// 容器/字符串均纯 C++ 类型（Godot 类型文件级 static 有引擎内存初始化前构造 segfault 教训）。
static const SmithData &_smith() {
	static SmithData s_data;
	if (!s_data.loaded) {
		s_data.loaded = true;
		_smith_load_hardcoded(s_data); // 兜底全表
		_smith_apply_json(s_data);     // JSON 优先（同 result_id 覆盖，新 result_id 追加）
	}
	return s_data;
}

void GameMenu::_build_forge_page() {
	auto add_line = [&](const String &text, float x, float y, int size, const Color &c) {
		Label *l = memnew(Label);
		l->set_text(text);
		l->add_theme_font_size_override("font_size", size);
		l->add_theme_color_override("font_color", c);
		l->set_position(Vector2(x, y));
		add_child(l);
		_page_nodes.push_back(l);
	};

	Color head_c(1.0f, 0.85f, 0.5f);
	Color body_c(0.85f, 0.85f, 0.85f);
	Color dim_c(0.45f, 0.45f, 0.45f);
	Color sel_c(1.0f, 0.95f, 0.6f);
	Color ok_c(0.6f, 1.0f, 0.6f);
	Color bad_c(1.0f, 0.5f, 0.5f);

	// 标题
	Label *title = memnew(Label);
	title->set_text(LOC("—— 熔炼炉 ——"));
	title->add_theme_font_size_override("font_size", 13);
	title->add_theme_color_override("font_color", Color(1.0f, 0.9f, 0.5f));
	title->set_position(Vector2(185, 36));
	add_child(title);
	_page_nodes.push_back(title);

	// 左侧侧边栏（4 子页标签竖排，同背包筛选行：非焦点仅高亮色，焦点时选中项方括号括起）
	static const char *SUB_NAMES[4] = { "炼丹", "装备铸造", "法宝铸造", "装备强化" };
	for (int i = 0; i < 4; i++) {
		bool is_sel = (i == _forge_sub);
		Label *sl = memnew(Label);
		if (_forge_sidebar_focus) {
			sl->set_text(is_sel ? LOC("[") + LOC(SUB_NAMES[i]) + LOC("]") : LOC(SUB_NAMES[i]));
		} else {
			sl->set_text(LOC(SUB_NAMES[i]));
		}
		sl->add_theme_color_override("font_color", is_sel ? sel_c : dim_c);
		sl->add_theme_font_size_override("font_size", 9);
		sl->set_position(Vector2(12, 60 + i * 22));
		add_child(sl);
		_page_nodes.push_back(sl);
	}

	// 右侧主区域
	switch (_forge_sub) {
		case 0: _build_forge_alchemy(); break;
		case 1: _build_forge_equip(); break;
		case 2: _build_forge_artifact(); break;
		case 3: _build_forge_upgrade(); break;
	}
}

// 子页 0：炼丹（调用 AlchemySystem 既有 API，与旧 _build_alchemy_page 一致）
void GameMenu::_build_forge_alchemy() {
	auto add_line = [&](const String &text, float x, float y, int size, const Color &c) {
		Label *l = memnew(Label);
		l->set_text(text);
		l->add_theme_font_size_override("font_size", size);
		l->add_theme_color_override("font_color", c);
		l->set_position(Vector2(x, y));
		add_child(l);
		_page_nodes.push_back(l);
	};

	Color head_c(1.0f, 0.85f, 0.5f);
	Color body_c(0.85f, 0.85f, 0.85f);
	Color dim_c(0.45f, 0.45f, 0.45f);
	Color sel_c(1.0f, 0.95f, 0.6f);
	Color ok_c(0.6f, 1.0f, 0.6f);
	Color bad_c(1.0f, 0.5f, 0.5f);

	AlchemySystem *al = _player ? _player->get_alchemy() : nullptr;
	if (!al) {
		add_line(LOC("（丹炉未备）"), 80.0f, 60.0f, 9, dim_c);
		return;
	}

	// 顶部草药持有数
	static const char *HERB_IDS[] = {
		"zhi_xue_cao", "ju_ling_cao", "bing_xin_lian", "chi_yan_hua",
		"jin_gang_teng", "wu_dao_cha", "qian_nian_ling_zhi"
	};
	Inventory *inv = _player->get_inventory();
	ItemDatabase *db = ItemDatabase::get_singleton();
	String herb_line;
	for (int i = 0; i < 7; i++) {
		const Item *def = db ? db->get_item(StringName(HERB_IDS[i])) : nullptr;
		if (i > 0) herb_line += " ";
		herb_line += (def ? LOC(def->name) : String(HERB_IDS[i])) + LOC("×") +
			String::num_int64(inv ? inv->get_item_count(StringName(HERB_IDS[i])) : 0);
	}
	add_line(herb_line, 80.0f, 58.0f, 8, head_c);

	// 丹方卡片（GridList，3 列）
	Array recipes = al->get_recipe_list();
	static const int GRID_COLS = 3;
	_forge_sel = CLAMP(_forge_sel, 0, (int)recipes.size() - 1);
	Array items;
	for (int i = 0; i < recipes.size(); i++) {
		Dictionary r = recipes[i];
		Dictionary cell;
		cell["text"] = String(r["name"]);
		cell["item_id"] = String(r.get("id", ""));
		bool locked = bool(r["realm_locked"]);
		bool can = bool(r["can_craft"]);
		if (locked) {
			cell["dim"] = true;
			cell["color"] = Color(0.5f, 0.5f, 0.5f, 1.0f);
		} else if (can) {
			cell["color"] = ok_c;
		} else {
			cell["color"] = bad_c;
		}
		items.push_back(cell);
	}
	GridList *grid = memnew(GridList);
	grid->set_position(Vector2(80, 78));
	grid->set_size(Vector2(360, 84)); // 3 行窗口
	add_child(grid);
	grid->set_columns(GRID_COLS);
	grid->set_cell_size(Vector2(120, 28));
	grid->set_items(items);
	grid->set_selected(_forge_sel);
	_page_nodes.push_back(grid);

	// 选中丹方详情
	Dictionary selr = recipes[_forge_sel];
	String detail = LOC(String(selr["name"])) + LOC("  ") + LOC(String(selr["effect"]));
	if (bool(selr["realm_locked"])) detail += LOC("  （金丹起）");
	float detail_x = 80.0f;
	if (_make_icon_rect(this, _page_nodes,
			_load_icon_tex("res://assets/textures/items/item_" + String(selr.get("id", "")) + ".png"),
			Vector2(80.0f, 167.0f), Vector2(16.0f, 16.0f)))
		detail_x = 100.0f;
	add_line(detail, detail_x, 170.0f, 9, sel_c);
	String mat_line = LOC("材料 ");
	Array mats = selr["mats"];
	for (int j = 0; j < mats.size(); j++) {
		Dictionary m = mats[j];
		if (j > 0) mat_line += LOC(" + ");
		mat_line += String(m["name"]) + LOC("×") + String::num_int64((int)m["need"]) +
			LOC("(") + String::num_int64((int)m["have"]) + LOC(")");
	}
	add_line(mat_line, 80.0f, 184.0f, 8, bool(selr["can_craft"]) ? dim_c : bad_c);

	// 炼制结果提示
	if (!_forge_msg.is_empty()) {
		bool ok = _forge_msg.contains(LOC("炼成"));
		add_line(_forge_msg, 80.0f, 250.0f, 10, ok ? ok_c : bad_c);
	} else {
		add_line(LOC("↑/↓←/→ 选方  X 炼制。炼制亦修行：每炉喂练气 +5。↑顶行/←左列进侧边栏"), 80.0f, 250.0f, 8, dim_c);
	}
}

// 子页 1：装备铸造（硬编码配方 5 条，扣材料给装备）
void GameMenu::_build_forge_equip() {
	auto add_line = [&](const String &text, float x, float y, int size, const Color &c) {
		Label *l = memnew(Label);
		l->set_text(text);
		l->add_theme_font_size_override("font_size", size);
		l->add_theme_color_override("font_color", c);
		l->set_position(Vector2(x, y));
		add_child(l);
		_page_nodes.push_back(l);
	};

	Color head_c(1.0f, 0.85f, 0.5f);
	Color body_c(0.85f, 0.85f, 0.85f);
	Color dim_c(0.45f, 0.45f, 0.45f);
	Color sel_c(1.0f, 0.95f, 0.6f);
	Color ok_c(0.6f, 1.0f, 0.6f);
	Color bad_c(1.0f, 0.5f, 0.5f);

	// 铸造配方：data/smithing.json 优先 + 硬编码兜底（_smith() 惰性加载）
	const std::vector<SmithCastRecipe> &recipes = _smith().equip_cast;
	const int recipe_count = (int)recipes.size();

	Inventory *inv = _player ? _player->get_inventory() : nullptr;

	_forge_sel = CLAMP(_forge_sel, 0, recipe_count - 1);

	// 铸造列表（>5 条时紧凑行距 20px，>8 条时跟随选中项滚动窗口，保证不越过底栏）
	add_line(LOC("— 装备铸造 —"), 80.0f, 54.0f, 10, head_c);
	const bool compact = recipe_count > 5;
	const float start_y = compact ? 72.0f : 76.0f;
	const float row_step = compact ? 20.0f : 22.0f;
	const float mat_dy = compact ? 9.0f : 10.0f;
	const int max_vis = 8;
	int start_idx = 0;
	if (recipe_count > max_vis) {
		start_idx = CLAMP(_forge_sel - max_vis / 2, 0, recipe_count - max_vis);
	}
	const int end_idx = Math::min(recipe_count, start_idx + max_vis);
	for (int i = start_idx; i < end_idx; i++) {
		const SmithCastRecipe &r = recipes[i];
		bool is_sel = (i == _forge_sel);
		int have1 = inv ? inv->get_item_count(StringName(r.mat1_id.c_str())) : 0;
		int have2 = inv ? inv->get_item_count(StringName(r.mat2_id.c_str())) : 0;
		bool enough = have1 >= r.mat1_qty && have2 >= r.mat2_qty;
		float y = start_y + (i - start_idx) * row_step;
		_make_icon_rect(this, _page_nodes,
				_load_icon_tex("res://assets/textures/items/item_" + String(r.result_id.c_str()) + ".png"),
				Vector2(60.0f, y + 1.0f), Vector2(16.0f, 16.0f));
		String prefix = is_sel ? LOC("▶ ") : LOC("  ");
		add_line(prefix + LOC(r.result_name.c_str()), 80.0f, y, 9, is_sel ? sel_c : (enough ? body_c : dim_c));
		String mat = LOC(r.mat1_name.c_str()) + LOC("×") + String::num_int64(r.mat1_qty) +
			LOC("(") + String::num_int64(have1) + LOC(") + ") +
			LOC(r.mat2_name.c_str()) + LOC("×") + String::num_int64(r.mat2_qty) +
			LOC("(") + String::num_int64(have2) + LOC(")");
		add_line(mat, 100.0f, y + mat_dy, 8, is_sel ? (enough ? ok_c : bad_c) : dim_c);
	}

	// 结果提示
	if (!_forge_msg.is_empty()) {
		bool ok = _forge_msg.contains(LOC("铸造"));
		add_line(_forge_msg, 80.0f, 250.0f, 10, ok ? ok_c : bad_c);
	} else {
		add_line(LOC("↑/↓ 选配方  X 铸造（材料够绿色，不够红色）  ↑顶行/←左列进侧边栏"), 80.0f, 250.0f, 8, dim_c);
	}
}

// 子页 2：法宝铸造（硬编码配方 2~3 条，扣材料→ArtifactSystem::acquire）
void GameMenu::_build_forge_artifact() {
	auto add_line = [&](const String &text, float x, float y, int size, const Color &c) {
		Label *l = memnew(Label);
		l->set_text(text);
		l->add_theme_font_size_override("font_size", size);
		l->add_theme_color_override("font_color", c);
		l->set_position(Vector2(x, y));
		add_child(l);
		_page_nodes.push_back(l);
	};

	Color head_c(1.0f, 0.85f, 0.5f);
	Color body_c(0.85f, 0.85f, 0.85f);
	Color dim_c(0.45f, 0.45f, 0.45f);
	Color sel_c(1.0f, 0.95f, 0.6f);
	Color ok_c(0.6f, 1.0f, 0.6f);
	Color bad_c(1.0f, 0.5f, 0.5f);

	// 法宝铸造配方：data/smithing.json 优先 + 硬编码兜底（_smith() 惰性加载）
	const std::vector<SmithCastRecipe> &recipes = _smith().artifact_cast;
	const int recipe_count = (int)recipes.size();

	Inventory *inv = _player ? _player->get_inventory() : nullptr;
	ArtifactSystem *arts = _player ? _player->get_artifacts() : nullptr;

	_forge_sel = CLAMP(_forge_sel, 0, recipe_count - 1);

	add_line(LOC("— 法宝铸造 —"), 80.0f, 54.0f, 10, head_c);
	const bool compact = recipe_count > 5;
	const float start_y = compact ? 72.0f : 76.0f;
	const float row_step = compact ? 20.0f : 22.0f;
	const float mat_dy = compact ? 9.0f : 10.0f;
	const int max_vis = 8;
	int start_idx = 0;
	if (recipe_count > max_vis) {
		start_idx = CLAMP(_forge_sel - max_vis / 2, 0, recipe_count - max_vis);
	}
	const int end_idx = Math::min(recipe_count, start_idx + max_vis);
	for (int i = start_idx; i < end_idx; i++) {
		const SmithCastRecipe &r = recipes[i];
		bool is_sel = (i == _forge_sel);
		int have1 = inv ? inv->get_item_count(StringName(r.mat1_id.c_str())) : 0;
		int have2 = inv ? inv->get_item_count(StringName(r.mat2_id.c_str())) : 0;
		bool enough = have1 >= r.mat1_qty && have2 >= r.mat2_qty;
		bool already_owned = arts && arts->is_owned(StringName(r.result_id.c_str()));
		float y = start_y + (i - start_idx) * row_step;
		_make_icon_rect(this, _page_nodes,
				_load_icon_tex("res://assets/textures/artifacts/artifact_" + String(r.result_id.c_str()) + ".png"),
				Vector2(60.0f, y + 1.0f), Vector2(16.0f, 16.0f));
		String prefix = is_sel ? LOC("▶ ") : LOC("  ");
		String name = LOC(r.result_name.c_str());
		if (already_owned) name += LOC("（已拥有）");
		add_line(prefix + name, 80.0f, y, 9, is_sel ? sel_c : (already_owned ? dim_c : (enough ? ok_c : bad_c)));
		String mat = LOC(r.mat1_name.c_str()) + LOC("×") + String::num_int64(r.mat1_qty) +
			LOC("(") + String::num_int64(have1) + LOC(") + ") +
			LOC(r.mat2_name.c_str()) + LOC("×") + String::num_int64(r.mat2_qty) +
			LOC("(") + String::num_int64(have2) + LOC(")");
		add_line(mat, 100.0f, y + mat_dy, 8, is_sel ? (enough ? ok_c : bad_c) : dim_c);
	}

	if (!_forge_msg.is_empty()) {
		bool ok = _forge_msg.contains(LOC("铸造")) || _forge_msg.contains(LOC("习得"));
		add_line(_forge_msg, 80.0f, 250.0f, 10, ok ? ok_c : bad_c);
	} else {
		add_line(LOC("↑/↓ 选配方  X 铸造法宝（材料够绿色，不够红色）  ↑顶行/←左列进侧边栏"), 80.0f, 250.0f, 8, dim_c);
	}
}

// 子页 3：装备强化（选中装备，消耗材料提升 attack_bonus/defense_bonus，上限 +10）
void GameMenu::_build_forge_upgrade() {
	auto add_line = [&](const String &text, float x, float y, int size, const Color &c) {
		Label *l = memnew(Label);
		l->set_text(text);
		l->add_theme_font_size_override("font_size", size);
		l->add_theme_color_override("font_color", c);
		l->set_position(Vector2(x, y));
		add_child(l);
		_page_nodes.push_back(l);
	};

	Color head_c(1.0f, 0.85f, 0.5f);
	Color body_c(0.85f, 0.85f, 0.85f);
	Color dim_c(0.45f, 0.45f, 0.45f);
	Color sel_c(1.0f, 0.95f, 0.6f);
	Color ok_c(0.6f, 1.0f, 0.6f);
	Color bad_c(1.0f, 0.5f, 0.5f);

	add_line(LOC("— 装备强化 —"), 80.0f, 56.0f, 10, head_c);

	Inventory *inv = _player ? _player->get_inventory() : nullptr;
	ItemDatabase *db = ItemDatabase::get_singleton();

	// 收集所有背包中的装备（type=3）
	struct EquipEntry {
		StringName id;
		String name;
		int qty;
		int extra_atk;
		int extra_def;
	};
	std::vector<EquipEntry> equips;
	if (inv && db) {
		for (int i = 0; i < inv->get_capacity(); i++) {
			Dictionary slot = inv->get_slot(i);
			if (slot.is_empty()) continue;
			StringName sid = StringName(String(slot["id"]));
			const Item *def = db->get_item(sid);
			if (!def || def->type != Item::EQUIPMENT) continue;
			// 去重：如果已有同 id 条目，加数量
			bool found = false;
			for (auto &e : equips) {
				if (e.id == sid) { e.qty += int(slot["quantity"]); found = true; break; }
			}
			if (!found) {
				EquipEntry ee;
				ee.id = sid;
				ee.name = LOC(def->name);
				ee.qty = int(slot["quantity"]);
				ee.extra_atk = inv->get_item_extra_atk(sid);
				ee.extra_def = inv->get_item_extra_def(sid);
				equips.push_back(ee);
			}
		}
		// 也检查已装备的
		for (int i = 0; i < 3; i++) {
			StringName eid = _player->get_equipment_in_slot(i);
			if (eid.is_empty()) continue;
			const Item *def = db->get_item(eid);
			if (!def) continue;
			bool found = false;
			for (auto &e : equips) {
				if (e.id == eid) { found = true; break; }
			}
			if (!found) {
				EquipEntry ee;
				ee.id = eid;
				ee.name = LOC(def->name);
				ee.qty = 1;
				ee.extra_atk = inv ? inv->get_item_extra_atk(eid) : 0;
				ee.extra_def = inv ? inv->get_item_extra_def(eid) : 0;
				equips.push_back(ee);
			}
		}
	}

	int count = (int)equips.size();
	if (count == 0) {
		add_line(LOC("（背包中无装备）"), 80.0f, 76.0f, 9, dim_c);
		return;
	}

	_forge_sel = CLAMP(_forge_sel, 0, count - 1);

	// 检查强化材料（smithing.json enhance 段；默认 5 中品灵石 + 1 玄冰髓）
	const SmithEnhanceDefs &enh = _smith().enhance;
	CurrencySystem *cs = CurrencySystem::get_singleton();
	bool can_upgrade = false;
	if (cs && inv) {
		int cur_cost = enh.cost_currency_qty * CurrencySystem::tier_value(enh.cost_currency_tier); // 5 中品 = 50 下品
		can_upgrade = cs->can_afford(cur_cost) && inv->get_item_count(StringName(enh.cost_item_id.c_str())) >= enh.cost_item_qty;
	}

	const int max_vis = 5;
	int start_idx = 0;
	if (count > max_vis) {
		start_idx = CLAMP(_forge_sel - max_vis / 2, 0, count - max_vis);
	}
	const int end_idx = Math::min(count, start_idx + max_vis);
	for (int i = start_idx; i < end_idx; i++) {
		bool is_sel = (i == _forge_sel);
		float y = 76.0f + (i - start_idx) * 20;
		_make_icon_rect(this, _page_nodes,
				_load_icon_tex("res://assets/textures/items/item_" + String(equips[i].id) + ".png"),
				Vector2(60.0f, y + 1.0f), Vector2(16.0f, 16.0f));
		String prefix = is_sel ? LOC("▶ ") : LOC("  ");
		int bonus = equips[i].extra_atk + equips[i].extra_def;
		bool capped = bonus >= enh.max_bonus;
		String line = prefix + equips[i].name + LOC(" ×") + String::num_int64(equips[i].qty);
		String bonus_str;
		if (equips[i].extra_atk > 0) bonus_str += LOC(" 攻+") + String::num_int64(equips[i].extra_atk);
		if (equips[i].extra_def > 0) bonus_str += LOC(" 防+") + String::num_int64(equips[i].extra_def);
		if (bonus_str.is_empty()) bonus_str = LOC(" 未强化");
		add_line(line + bonus_str, 80.0f, y, 9, is_sel ? sel_c : body_c);
	}

	// 详情行（费用/加成/上限全部由 enhance 数据拼装，默认值渲染与原文案逐字节一致）
	add_line(LOC("选中: ") + equips[_forge_sel].name + LOC("  强化 ") +
		String::num_int64(equips[_forge_sel].extra_atk + equips[_forge_sel].extra_def) +
		TXT("/") + String::num_int64(enh.max_bonus),
		80.0f, 180.0f, 9, sel_c);
	String gain_txt = (enh.atk_per_upgrade == enh.def_per_upgrade)
		? TXT("攻/防 +") + String::num_int64(enh.atk_per_upgrade)
		: TXT("攻+") + String::num_int64(enh.atk_per_upgrade) + TXT(" 防+") + String::num_int64(enh.def_per_upgrade);
	add_line(TXT("消耗: ") + String::num_int64(enh.cost_currency_qty) + TXT(" ") + LOC(enh.cost_currency_name.c_str()) +
		TXT(" + ") + String::num_int64(enh.cost_item_qty) + TXT(" ") + LOC(enh.cost_item_name.c_str()) +
		TXT("  → ") + gain_txt + TXT("（上限 +") + String::num_int64(enh.max_bonus) + TXT("）"),
		80.0f, 194.0f, 8, dim_c);

	if (!_forge_msg.is_empty()) {
		bool ok = _forge_msg.contains(LOC("强化"));
		add_line(_forge_msg, 80.0f, 250.0f, 10, ok ? ok_c : bad_c);
	} else {
		add_line(LOC("↑/↓ 选装备  X 强化（材料够绿色，不够红色）  ↑顶行/←左列进侧边栏"), 80.0f, 250.0f, 8, dim_c);
	}
}

void GameMenu::_handle_forge_input() {
	Input *input = Input::get_singleton();
	static const int SUB_COUNT = 4;

	if (_forge_sidebar_focus) {
		// 侧边栏焦点模式：↑/↓ 切子页，X/↓ 确认返回内容
		if (input->is_action_just_pressed("up")) {
			_forge_sub = (_forge_sub - 1 + SUB_COUNT) % SUB_COUNT;
			_forge_sel = 0;
			_forge_msg = String();
			_rebuild_page();
			return;
		}
		if (input->is_action_just_pressed("down")) {
			_forge_sub = (_forge_sub + 1) % SUB_COUNT;
			_forge_sel = 0;
			_forge_msg = String();
			_rebuild_page();
			return;
		}
		if (input->is_action_just_pressed("interact")) {
			// X 确认 → 返回内容区
			_forge_sidebar_focus = false;
			_forge_sel = 0;
			_forge_msg = String();
			_rebuild_page();
			return;
		}
		return;
	}

	// 内容区模式：各子页处理 ↑/↓←/→ 导航内容，↑ 顶行进侧边栏
	switch (_forge_sub) {
		case 0: _handle_forge_alchemy_input(); break;
		case 1: _handle_forge_equip_input(); break;
		case 2: _handle_forge_artifact_input(); break;
		case 3: _handle_forge_upgrade_input(); break;
	}
}

void GameMenu::_handle_forge_alchemy_input() {
	AlchemySystem *al = _player ? _player->get_alchemy() : nullptr;
	if (!al) return;
	Input *input = Input::get_singleton();
	Array recipes = al->get_recipe_list();
	int count = recipes.size();
	if (count == 0) return;
	_forge_sel = CLAMP(_forge_sel, 0, count - 1);
	static const int GRID_COLS = 3;
	if (input->is_action_just_pressed("up")) {
		// 顶行 ↑ 进侧边栏子页选择
		if (_forge_sel < GRID_COLS) {
			_forge_sidebar_focus = true;
			_rebuild_page();
			return;
		}
		_forge_sel = Math::max(0, _forge_sel - GRID_COLS);
		_rebuild_page();
	}
	if (input->is_action_just_pressed("down")) {
		_forge_sel = Math::min(count - 1, _forge_sel + GRID_COLS);
		_rebuild_page();
	}
	if (input->is_action_just_pressed("left")) {
		if (_forge_sel % GRID_COLS > 0) {
			_forge_sel = Math::max(0, _forge_sel - 1);
			_rebuild_page();
		} else {
			// 最左列 ← 进侧边栏子页选择
			_forge_sidebar_focus = true;
			_rebuild_page();
		}
	}
	if (input->is_action_just_pressed("right")) {
		if (_forge_sel % GRID_COLS < GRID_COLS - 1) {
			_forge_sel = Math::min(count - 1, _forge_sel + 1);
			_rebuild_page();
		}
	}
	if (input->is_action_just_pressed("interact")) {
		int sel = CLAMP(_forge_sel, 0, (int)recipes.size() - 1);
		if (sel >= 0) {
			StringName id = Dictionary(recipes[sel])["id"];
			al->craft(id);
			_forge_msg = al->get_last_message();
			_forge_msg_t = 2.5f;
			_rebuild_page();
		}
	}
}

void GameMenu::_handle_forge_equip_input() {
	Input *input = Input::get_singleton();
	// 铸造配方：data/smithing.json 优先 + 硬编码兜底（_smith() 惰性加载）
	const std::vector<SmithCastRecipe> &recipes = _smith().equip_cast;
	const int recipe_count = (int)recipes.size();
	if (recipe_count == 0) return;
	_forge_sel = CLAMP(_forge_sel, 0, recipe_count - 1);
	if (input->is_action_just_pressed("up")) {
		// 首行 ↑ 进侧边栏子页选择
		if (_forge_sel == 0) {
			_forge_sidebar_focus = true;
			_rebuild_page();
			return;
		}
		_forge_sel = Math::max(0, _forge_sel - 1);
		_rebuild_page();
	}
	if (input->is_action_just_pressed("down")) {
		_forge_sel = Math::min(recipe_count - 1, _forge_sel + 1);
		_rebuild_page();
	}
	if (input->is_action_just_pressed("left")) {
		if (_forge_sel == 0) {
			_forge_sidebar_focus = true;
			_rebuild_page();
			return;
		}
		_forge_sel = Math::max(0, _forge_sel - 1);
		_rebuild_page();
	}
	if (input->is_action_just_pressed("right")) {
		_forge_sel = Math::min(recipe_count - 1, _forge_sel + 1);
		_rebuild_page();
	}
	if (input->is_action_just_pressed("interact")) {
		Inventory *inv = _player ? _player->get_inventory() : nullptr;
		if (!inv) return;
		const SmithCastRecipe &r = recipes[CLAMP(_forge_sel, 0, recipe_count - 1)];
		int have1 = inv->get_item_count(StringName(r.mat1_id.c_str()));
		int have2 = inv->get_item_count(StringName(r.mat2_id.c_str()));
		if (have1 < r.mat1_qty || have2 < r.mat2_qty) {
			_forge_msg = LOC("材料不足，无法铸造");
			_forge_msg_t = 2.5f;
			_rebuild_page();
			return;
		}
		inv->remove_item(StringName(r.mat1_id.c_str()), r.mat1_qty);
		inv->remove_item(StringName(r.mat2_id.c_str()), r.mat2_qty);
		inv->add_item(StringName(r.result_id.c_str()), 1);
		_forge_msg = LOC("铸造成功！获得 ") + LOC(r.result_name.c_str());
		_forge_msg_t = 2.5f;
		_rebuild_page();
	}
}

void GameMenu::_handle_forge_artifact_input() {
	Input *input = Input::get_singleton();
	// 法宝铸造配方：data/smithing.json 优先 + 硬编码兜底（_smith() 惰性加载）
	const std::vector<SmithCastRecipe> &recipes = _smith().artifact_cast;
	const int recipe_count = (int)recipes.size();
	if (recipe_count == 0) return;
	_forge_sel = CLAMP(_forge_sel, 0, recipe_count - 1);
	if (input->is_action_just_pressed("up")) {
		// 首行 ↑ 进侧边栏子页选择
		if (_forge_sel == 0) {
			_forge_sidebar_focus = true;
			_rebuild_page();
			return;
		}
		_forge_sel = Math::max(0, _forge_sel - 1);
		_rebuild_page();
	}
	if (input->is_action_just_pressed("down")) {
		_forge_sel = Math::min(recipe_count - 1, _forge_sel + 1);
		_rebuild_page();
	}
	if (input->is_action_just_pressed("left")) {
		if (_forge_sel == 0) {
			_forge_sidebar_focus = true;
			_rebuild_page();
			return;
		}
		_forge_sel = Math::max(0, _forge_sel - 1);
		_rebuild_page();
	}
	if (input->is_action_just_pressed("right")) {
		_forge_sel = Math::min(recipe_count - 1, _forge_sel + 1);
		_rebuild_page();
	}
	if (input->is_action_just_pressed("interact")) {
		Inventory *inv = _player ? _player->get_inventory() : nullptr;
		ArtifactSystem *arts = _player ? _player->get_artifacts() : nullptr;
		if (!inv || !arts) return;
		const SmithCastRecipe &r = recipes[CLAMP(_forge_sel, 0, recipe_count - 1)];
		StringName res_id = StringName(r.result_id.c_str());
		if (arts->is_owned(res_id)) {
			_forge_msg = LOC("已拥有该法宝");
			_forge_msg_t = 2.5f;
			_rebuild_page();
			return;
		}
		int have1 = inv->get_item_count(StringName(r.mat1_id.c_str()));
		int have2 = inv->get_item_count(StringName(r.mat2_id.c_str()));
		if (have1 < r.mat1_qty || have2 < r.mat2_qty) {
			_forge_msg = LOC("材料不足，无法铸造法宝");
			_forge_msg_t = 2.5f;
			_rebuild_page();
			return;
		}
		inv->remove_item(StringName(r.mat1_id.c_str()), r.mat1_qty);
		inv->remove_item(StringName(r.mat2_id.c_str()), r.mat2_qty);
		arts->acquire(res_id);
		_forge_msg = LOC("铸造成功！习得法宝 ") + LOC(r.result_name.c_str());
		_forge_msg_t = 2.5f;
		_rebuild_page();
	}
}

void GameMenu::_handle_forge_upgrade_input() {
	Input *input = Input::get_singleton();
	// 先收集背包+已装备列表
	Inventory *inv = _player ? _player->get_inventory() : nullptr;
	ItemDatabase *db = ItemDatabase::get_singleton();
	struct EquipEntry {
		StringName id;
		String name;
		int qty;
		int extra_atk;
		int extra_def;
	};
	std::vector<EquipEntry> equips;
	if (inv && db) {
		for (int i = 0; i < inv->get_capacity(); i++) {
			Dictionary slot = inv->get_slot(i);
			if (slot.is_empty()) continue;
			StringName sid = StringName(String(slot["id"]));
			const Item *def = db->get_item(sid);
			if (!def || def->type != Item::EQUIPMENT) continue;
			bool found = false;
			for (auto &e : equips) { if (e.id == sid) { e.qty += int(slot["quantity"]); found = true; break; } }
			if (!found) {
				EquipEntry ee;
				ee.id = sid; ee.name = LOC(def->name); ee.qty = int(slot["quantity"]);
				ee.extra_atk = inv->get_item_extra_atk(sid); ee.extra_def = inv->get_item_extra_def(sid);
				equips.push_back(ee);
			}
		}
		for (int i = 0; i < 3; i++) {
			StringName eid = _player->get_equipment_in_slot(i);
			if (eid.is_empty()) continue;
			const Item *def = db->get_item(eid);
			if (!def) continue;
			bool found = false;
			for (auto &e : equips) { if (e.id == eid) { found = true; break; } }
			if (!found) {
				EquipEntry ee;
				ee.id = eid; ee.name = LOC(def->name); ee.qty = 1;
				ee.extra_atk = inv ? inv->get_item_extra_atk(eid) : 0;
				ee.extra_def = inv ? inv->get_item_extra_def(eid) : 0;
				equips.push_back(ee);
			}
		}
	}
	int count = (int)equips.size();
	if (count == 0) return;
	_forge_sel = CLAMP(_forge_sel, 0, count - 1);

	if (input->is_action_just_pressed("up")) {
		if (_forge_sel == 0) {
			_forge_sidebar_focus = true;
			_rebuild_page();
			return;
		}
		_forge_sel = Math::max(0, _forge_sel - 1);
		_rebuild_page();
	}
	if (input->is_action_just_pressed("down")) {
		_forge_sel = Math::min(count - 1, _forge_sel + 1);
		_rebuild_page();
	}

	if (input->is_action_just_pressed("interact")) {
		// 强化费用/加成/上限：smithing.json enhance 段（默认值行为与原硬编码逐字一致）
		const SmithEnhanceDefs &enh = _smith().enhance;
		StringName eid = equips[_forge_sel].id;
		int bonus = equips[_forge_sel].extra_atk + equips[_forge_sel].extra_def;
		if (bonus >= enh.max_bonus) {
			_forge_msg = TXT("已达强化上限 +") + String::num_int64(enh.max_bonus);
			_forge_msg_t = 2.5f;
			_rebuild_page();
			return;
		}
		CurrencySystem *cs = CurrencySystem::get_singleton();
		if (!cs || !inv) return;
		int cur_cost = enh.cost_currency_qty * CurrencySystem::tier_value(enh.cost_currency_tier);
		if (!cs->can_afford(cur_cost) || inv->get_item_count(StringName(enh.cost_item_id.c_str())) < enh.cost_item_qty) {
			_forge_msg = TXT("材料不足：需要 ") + String::num_int64(enh.cost_currency_qty) + TXT(" ") +
				LOC(enh.cost_currency_name.c_str()) + TXT(" + ") + String::num_int64(enh.cost_item_qty) +
				TXT(" ") + LOC(enh.cost_item_name.c_str());
			_forge_msg_t = 2.5f;
			_rebuild_page();
			return;
		}
		cs->spend(cur_cost);
		inv->remove_item(StringName(enh.cost_item_id.c_str()), enh.cost_item_qty);
		inv->upgrade_item(eid, enh.atk_per_upgrade, enh.def_per_upgrade);
		String gain = (enh.atk_per_upgrade == enh.def_per_upgrade)
			? TXT(" 攻防+") + String::num_int64(enh.atk_per_upgrade)
			: TXT(" 攻+") + String::num_int64(enh.atk_per_upgrade) + TXT(" 防+") + String::num_int64(enh.def_per_upgrade);
		_forge_msg = LOC("强化成功！") + equips[_forge_sel].name + gain;
		_forge_msg_t = 2.5f;
		_rebuild_page();
	}
}

// ============================================================
// 任务页：已接取任务列表 + 目标进度/发布人/奖励详情。
// ============================================================

void GameMenu::_build_quest_page() {
	auto add_line = [&](const String &text, float x, float y, int size, const Color &c) {
		Label *l = memnew(Label);
		l->set_text(text);
		l->add_theme_font_size_override("font_size", size);
		l->add_theme_color_override("font_color", c);
		l->set_position(Vector2(x, y));
		add_child(l);
		_page_nodes.push_back(l);
	};
	add_line(LOC("—— 任务 ——"), 195.0f, 36.0f, 13, Color(1.0f, 0.9f, 0.5f));

	GameManager *gm = GameManager::get_singleton();
	QuestSystem *quests = gm ? gm->get_quests() : nullptr;
	if (!quests) {
		add_line(LOC("（任务系统尚未就绪）"), 70.0f, 80.0f, 9, Color(0.45f, 0.45f, 0.45f));
		return;
	}
	Array list = quests->get_quest_list(true);
	if (list.is_empty()) {
		add_line(LOC("（尚未接取任务，与带有 ! 标记的 NPC 交谈）"), 70.0f, 80.0f, 9, Color(0.55f, 0.55f, 0.55f));
		return;
	}
	_quest_sel = CLAMP(_quest_sel, 0, (int)list.size() - 1);
	Array cells;
	for (int i = 0; i < list.size(); i++) {
		Dictionary row = list[i];
		int state = int(row.get("state", 0));
		String state_name = state == QuestSystem::COMPLETED ? LOC("已完成") :
			(state == QuestSystem::READY ? LOC("可交付") : LOC("进行中"));
		Dictionary cell;
		cell["text"] = state_name + " " + LOC(String(row.get("title", "")));
		cell["color"] = state == QuestSystem::COMPLETED ? Color(0.5f, 0.5f, 0.5f) :
			(state == QuestSystem::READY ? Color(0.55f, 1.0f, 0.65f) : Color(0.9f, 0.9f, 0.85f));
		cells.push_back(cell);
	}
	GridList *grid = memnew(GridList);
	grid->set_position(Vector2(40, 62));
	grid->set_size(Vector2(400, 82));
	add_child(grid);
	grid->set_columns(2);
	grid->set_cell_size(Vector2(200, 26));
	grid->set_items(cells);
	grid->set_selected(_quest_sel);
	_page_nodes.push_back(grid);

	Dictionary selected = list[_quest_sel];
	add_line(LOC(String(selected.get("description", ""))), 40.0f, 152.0f, 9, Color(0.85f, 0.85f, 0.85f));
	add_line(LOC("目标：") + LOC(String(selected.get("objective", ""))), 40.0f, 172.0f, 10, Color(1.0f, 0.9f, 0.55f));
	add_line(LOC("发布人：") + LOC(String(selected.get("giver", ""))), 40.0f, 190.0f, 9, Color(0.65f, 0.75f, 0.9f));
	add_line(LOC("奖励：") + LOC(String(selected.get("reward", ""))), 40.0f, 208.0f, 9, Color(0.75f, 0.9f, 0.75f));
}

void GameMenu::_handle_quest_input() {
	GameManager *gm = GameManager::get_singleton();
	QuestSystem *quests = gm ? gm->get_quests() : nullptr;
	if (!quests)
		return;
	Array list = quests->get_quest_list(true);
	if (list.is_empty())
		return;
	Input *input = Input::get_singleton();
	int old = _quest_sel;
	if (input->is_action_just_pressed("up")) _quest_sel -= 2;
	if (input->is_action_just_pressed("down")) _quest_sel += 2;
	if (input->is_action_just_pressed("left")) _quest_sel--;
	if (input->is_action_just_pressed("right")) _quest_sel++;
	_quest_sel = CLAMP(_quest_sel, 0, (int)list.size() - 1);
	if (_quest_sel != old)
		_rebuild_page();
}

// ============================================================
// 图鉴页（Bestiary）：ESC 第 12 页（设置页之后），←/→ 切分类（物品/敌人/装备），
// ↑/↓ 选条目，X 循环备注标记（无 → ★重要 → 待收集 → 已收集 → 无），详情行显示名称/描述/来源。
// 备注保存在 Player._notes Dictionary，持久化到存档 pd["bestiary"]["notes"]。
// ============================================================

static const char *BESTIARY_CAT_NAMES[3] = { "物品", "敌人", "装备" };

void GameMenu::_bestiary_entry_detail(const String &p_id, int p_cat, String &r_name, String &r_desc) {
	// 从 ItemDatabase 或 EnemyDatabase 读取定义；无定义则 fallback
	if (p_cat == 1) {
		// 敌人
		const EnemyDef *edef = EnemyDatabase::get_def(p_id);
		if (edef) {
			r_name = LOC(edef->name.utf8().get_data());
			r_desc = LOC("击杀可获取修为与掉落物。");
			return;
		}
	}
	// 物品（含装备）
	const Item *item = ItemDatabase::get_singleton()->get_item(StringName(p_id));
	if (item) {
		r_name = LOC(item->name.utf8().get_data());
		r_desc = LOC(item->description.utf8().get_data());
		return;
	}
	// Fallback
	r_name = p_id;
	r_desc = LOC("未知条目");
}

// 备注循环档（X 循环切换；index 0 = 无备注）
static const char *BESTIARY_NOTE_CYCLE[4] = { "", "★重要", "待收集", "已收集" };

// 备注档中文名 → 序号（未命中返回 -1）
static int _bestiary_note_index(const String &p_note) {
	for (int i = 0; i < 4; i++) {
		if (TXT(BESTIARY_NOTE_CYCLE[i]) == p_note) {
			return i;
		}
	}
	return -1;
}

void GameMenu::_build_bestiary_page() {
	auto add_line = [&](const String &text, float x, float y, int size, const Color &c) {
		Label *l = memnew(Label);
		l->set_text(text);
		l->add_theme_font_size_override("font_size", size);
		l->add_theme_color_override("font_color", c);
		l->set_position(Vector2(x, y));
		add_child(l);
		_page_nodes.push_back(l);
	};

	Color head_c(1.0f, 0.85f, 0.5f);
	Color body_c(0.85f, 0.85f, 0.85f);
	Color dim_c(0.45f, 0.45f, 0.45f);
	Color sel_c(1.0f, 0.95f, 0.6f);
	Color note_c(0.6f, 1.0f, 0.6f);

	Label *title = memnew(Label);
	title->set_text(LOC("—— 图鉴 ——"));
	title->add_theme_font_size_override("font_size", 13);
	title->add_theme_color_override("font_color", Color(1.0f, 0.9f, 0.5f));
	title->set_position(Vector2(195, 36));
	add_child(title);
	_page_nodes.push_back(title);

	Player *p = _player;
	if (!p) {
		add_line(LOC("（玩家未就绪）"), 70.0f, 60.0f, 9, dim_c);
		return;
	}

	// 分类标签行：物品 | 敌人 | 装备（同背包筛选行：非焦点仅高亮色，焦点时选中项方括号括起）
	{
		float x = 60.0f;
		for (int i = 0; i < 3; i++) {
			String cat_text;
			if (_bestiary_cat_focus) {
				cat_text = i == _bestiary_cat ? LOC("[") + LOC(BESTIARY_CAT_NAMES[i]) + LOC("]") : LOC(BESTIARY_CAT_NAMES[i]);
			} else {
				cat_text = LOC(BESTIARY_CAT_NAMES[i]);
			}
			Color c = i == _bestiary_cat ? sel_c : dim_c;
			add_line(cat_text, x, 56.0f, 10, c);
			x += 80.0f;
		}
	}

	// 获取当前分类的已见过 id 列表
	Array seen_ids;
	switch (_bestiary_cat) {
		case 0: seen_ids = p->get_seen_items(); break;
		case 1: seen_ids = p->get_seen_enemies(); break;
		case 2: seen_ids = p->get_seen_equipment(); break;
	}
	_bestiary_sel = CLAMP(_bestiary_sel, 0, MAX(0, (int)seen_ids.size() - 1));

	if (seen_ids.is_empty()) {
		add_line(LOC("（尚未收录任何条目，拾取物品/击杀敌人后自动记录）"), 70.0f, 80.0f, 9, dim_c);
		return;
	}

	// 图鉴条目 GridList（3 列卡片）
	static const int GRID_COLS = 3;
	Array items;
	for (int i = 0; i < seen_ids.size(); i++) {
		String id = seen_ids[i];
		String name, desc;
		_bestiary_entry_detail(id, _bestiary_cat, name, desc);
		Dictionary cell;
		cell["text"] = name;
		if (_bestiary_cat == 1) {
			cell["icon_path"] = "res://assets/textures/boss_icons/boss_" + id + ".png";
		} else {
			cell["item_id"] = id;
		}
		// 有备注标记的条目加前缀色
		String note = p->get_note(id);
		if (!note.is_empty()) {
			cell["color"] = note_c;
		} else {
			cell["color"] = body_c;
		}
		items.push_back(cell);
	}
	GridList *grid = memnew(GridList);
	grid->set_position(Vector2(40, 76));
	grid->set_size(Vector2(400, 84)); // 3 行窗口
	add_child(grid);
	grid->set_columns(GRID_COLS);
	grid->set_cell_size(Vector2(133, 28));
	grid->set_items(items);
	grid->set_selected(_bestiary_sel);
	_page_nodes.push_back(grid);

	// 选中条目详情行 + 放大预览图标（24×24）
	float bestiary_detail_x = 40.0f;
	{
		String id = seen_ids[_bestiary_sel];
		String preview_path = (_bestiary_cat == 1)
			? ("res://assets/textures/boss_icons/boss_" + id + ".png")
			: ("res://assets/textures/items/item_" + id + ".png");
		if (_make_icon_rect(this, _page_nodes, _load_icon_tex(preview_path),
				Vector2(40.0f, 169.0f), Vector2(24.0f, 24.0f)))
			bestiary_detail_x = 70.0f;
		String name, desc;
		_bestiary_entry_detail(id, _bestiary_cat, name, desc);
		String detail = name + LOC("  ") + desc;
		add_line(detail, bestiary_detail_x, 170.0f, 9, sel_c);
	}

	// 备注行（选中条目）
	{
		String id = seen_ids[_bestiary_sel];
		String note = p->get_note(id);
		String note_line = LOC("备注: ");
		if (note.is_empty()) {
			note_line += LOC("（无，X 循环标记）");
		} else {
			note_line += LOC(note);
		}
		add_line(note_line, bestiary_detail_x, 184.0f, 8, dim_c);
	}

	// 提示信息
	if (!_bestiary_msg.is_empty()) {
		add_line(_bestiary_msg, 60.0f, 250.0f, 9, note_c);
	} else {
		add_line(LOC("↑/↓←/→ 选条目  X 备注  ←最左列/↑顶行 进分类  ESC 关闭"), 60.0f, 250.0f, 8, dim_c);
	}
}

void GameMenu::_handle_bestiary_input() {
	Player *p = _player;
	if (!p) return;
	Input *input = Input::get_singleton();

	if (_bestiary_cat_focus) {
		// 分类焦点模式：←/→ 切分类，↓/X 返回内容
		if (input->is_action_just_pressed("left")) {
			_bestiary_cat = (_bestiary_cat - 1 + 3) % 3;
			_bestiary_sel = 0;
			_rebuild_page();
			return;
		}
		if (input->is_action_just_pressed("right")) {
			_bestiary_cat = (_bestiary_cat + 1) % 3;
			_bestiary_sel = 0;
			_rebuild_page();
			return;
		}
		if (input->is_action_just_pressed("down")) {
			_bestiary_cat_focus = false;
			_bestiary_sel = 0;
			_rebuild_page();
			return;
		}
		if (input->is_action_just_pressed("interact")) {
			_bestiary_cat_focus = false;
			_bestiary_sel = 0;
			_rebuild_page();
			return;
		}
		return;
	}

	// 获取当前分类的已见过 id 列表
	Array seen_ids;
	switch (_bestiary_cat) {
		case 0: seen_ids = p->get_seen_items(); break;
		case 1: seen_ids = p->get_seen_enemies(); break;
		case 2: seen_ids = p->get_seen_equipment(); break;
	}
	// 内容区 ↑ 顶行 → 进分类焦点模式
	if (input->is_action_just_pressed("up")) {
		if (_bestiary_sel < 3 || seen_ids.is_empty()) {
			_bestiary_cat_focus = true;
			_rebuild_page();
			return;
		}
	}
	// ← 最左列 → 进分类焦点模式（空分类也能进）
	if (input->is_action_just_pressed("left")) {
		if (_bestiary_sel % 3 == 0 || seen_ids.is_empty()) {
			_bestiary_cat_focus = true;
			_rebuild_page();
			return;
		}
		// 不是最左列，正常左移
		if (_bestiary_sel % 3 > 0) {
			_bestiary_sel = Math::max(0, _bestiary_sel - 1);
			_rebuild_page();
			return;
		}
	}

	// 空分类下其余交互无意义，提前返回
	int count = seen_ids.size();
	if (count == 0) return;
	_bestiary_sel = CLAMP(_bestiary_sel, 0, count - 1);

	static const int GRID_COLS = 3;
	if (input->is_action_just_pressed("up")) {
		_bestiary_sel = Math::max(0, _bestiary_sel - GRID_COLS);
		_rebuild_page();
	}
	if (input->is_action_just_pressed("down")) {
		_bestiary_sel = Math::min(count - 1, _bestiary_sel + GRID_COLS);
		_rebuild_page();
	}
	if (input->is_action_just_pressed("left")) {
		if (_bestiary_sel % GRID_COLS > 0) {
			_bestiary_sel = Math::max(0, _bestiary_sel - 1);
			_rebuild_page();
		}
	}
	if (input->is_action_just_pressed("right")) {
		if (_bestiary_sel % GRID_COLS < GRID_COLS - 1) {
			_bestiary_sel = Math::min(count - 1, _bestiary_sel + 1);
			_rebuild_page();
		}
	}

	// X：循环备注标记 无 → ★重要 → 待收集 → 已收集 → 无
	if (input->is_action_just_pressed("interact")) {
		String id = seen_ids[_bestiary_sel];
		String cur = p->get_note(id);
		int idx = _bestiary_note_index(cur);
		if (idx < 0) idx = 0;
		int next_idx = (idx + 1) % 4;
		String nv = TXT(BESTIARY_NOTE_CYCLE[next_idx]);
		p->set_note(id, nv);
		_bestiary_msg = LOC("标记: ") + LOC(nv);
		_bestiary_msg_t = 2.0f;
		_rebuild_page();
	}
}

void GameMenu::_build_settings_page() {
	_refresh_settings_page();
}

// 设置页行序：0主音量 1语言 2窗口模式 3分辨率 4帧率 5垂直同步 6键位 7保存 8退出
static const int SETTINGS_ROWS = 9;
// 行距 22px（9 行须收进 270 高），行起始 y=66，行说明 y=66+9*22=264
static const int SETTINGS_ROW_H = 22;
// 窗口模式 3 档：窗口 / 无边框全屏 / 独占全屏（Godot 4 WINDOW_MODE_FULLSCREEN 即无边框全屏）
static const char *WMODE_NAMES[3] = { "窗口", "无边框全屏", "独占全屏" };
// 渲染比例固定 16:9（480×270）基准——stretch aspect=keep：非 16:9 比例（16:10/3:2/4:3/21:9）
// 由引擎居中黑边（letterbox）兼容，像素游戏标准（Celeste/HK 式）。不自动匹配比例、不延伸视野。
// 分辨率档（原生分辨率，常规游戏语义，全窗口模式可调）：
// 窗口/无边框全屏=窗口尺寸、独占全屏=显示模式（影响渲染精度）。
static const int FS_RES_PRESETS[][2] = {
	{ 1280, 720 }, { 1600, 900 }, { 1920, 1080 }, { 2560, 1440 }, { 3120, 2080 }, { 3840, 2160 },
};
static const int FS_RES_COUNT = 6;
// 垂直同步 2 档：关/开（Godot 原生支持 window_set_vsync_mode）
static const char *VSYNC_NAMES[2] = { "关", "开" };
// 帧率上限档动态生成（_build_fps_options）：按系统最高刷新率（screen_get_refresh_rate）裁剪，
// 常见档 + 系统上限 + 末尾 0（无限不锁帧）。无静态 FPS_PRESETS。

void GameMenu::_refresh_settings_page() {
	for (CanvasItem *n : _page_nodes) {
		if (n) n->queue_free();
	}
	_page_nodes.clear();

	if (_keybind_open) { // 键位配置子页
		_build_keybinds_page();
		return;
	}

	bool is_en = Localization::get_singleton() && Localization::get_singleton()->get_language() == "en";
	String lang_label = LOC("语言") + ": < " + LOC(is_en ? "English" : "中文") + " >";
	String vol = LOC("主音量") + "  < " + String::num_int64(int64_t(Math::round(_volume * 100.0f))) + "% >";
	String wmode = LOC("窗口模式") + "  < " + LOC(WMODE_NAMES[_window_mode_opt]) + " >";
	// 分辨率（原生分辨率，常规游戏语义，全窗口模式可调）：
	// 窗口/无边框全屏=窗口尺寸、独占全屏=显示模式（影响渲染精度）。
	String res = LOC("分辨率") + LOC("  < ") +
		String::num_int64(FS_RES_PRESETS[_fs_res_idx][0]) + LOC("×") + String::num_int64(FS_RES_PRESETS[_fs_res_idx][1]) + LOC(" >");
	String fps = LOC("帧率") + LOC("  < ") + (_max_fps == 0 ? LOC("无限") : String::num_int64(int64_t(_max_fps))) + LOC(" >");
	String vsync = LOC("垂直同步") + LOC("  < ") + LOC(VSYNC_NAMES[_vsync]) + LOC(" >");
	String names[SETTINGS_ROWS] = { vol, lang_label, wmode, res, fps, vsync, LOC("键位"), LOC("保存游戏"), LOC("退出游戏") };

	Label *title = memnew(Label);
	title->set_text(LOC("—— 设置 ——"));
	title->add_theme_font_size_override("font_size", 13);
	title->add_theme_color_override("font_color", Color(1.0f, 0.9f, 0.5f));
	title->set_position(Vector2(195, 34));
	add_child(title);
	_page_nodes.push_back(title);

	for (int i = 0; i < SETTINGS_ROWS; i++) {
		Label *l = memnew(Label);
		if (_saved_flash > 0.0f && i == 7) {
			l->set_text(LOC("   ") + LOC("已存档！"));
		} else if (i == _settings_sel) {
			l->set_text(LOC("▶ ") + names[i]);
		} else {
			l->set_text(LOC("   ") + names[i]);
		}
		l->add_theme_font_size_override("font_size", 9);
		Color c = i == _settings_sel ? Color(1.0f, 0.95f, 0.6f) : Color(0.85f, 0.85f, 0.85f);
		l->add_theme_color_override("font_color", c);
		l->set_position(Vector2(150, 66 + i * SETTINGS_ROW_H));
		add_child(l);
		_page_nodes.push_back(l);
	}

	// 分辨率行说明（全窗口模式可调）
	if (_settings_sel == 3) {
		Label *hint = memnew(Label);
		hint->set_text(LOC("←/→ 选择分辨率（独占全屏=显示模式；窗口/无边框全屏=窗口尺寸）"));
		hint->add_theme_font_size_override("font_size", 8);
		hint->add_theme_color_override("font_color", Color(0.55f, 0.6f, 0.7f));
		hint->set_position(Vector2(150, 66 + SETTINGS_ROWS * SETTINGS_ROW_H));
		add_child(hint);
		_page_nodes.push_back(hint);
	}
	// 帧率行说明
	if (_settings_sel == 4) {
		Label *hint = memnew(Label);
		hint->set_text(LOC("←/→ 选择帧率上限（按系统最高刷新率，无限=不锁帧）"));
		hint->add_theme_font_size_override("font_size", 8);
		hint->add_theme_color_override("font_color", Color(0.55f, 0.6f, 0.7f));
		hint->set_position(Vector2(150, 66 + SETTINGS_ROWS * SETTINGS_ROW_H));
		add_child(hint);
		_page_nodes.push_back(hint);
	}
	// 垂直同步行说明
	if (_settings_sel == 5) {
		Label *hint = memnew(Label);
		hint->set_text(LOC("←/→ 切换垂直同步（锁定显示器刷新率，消除画面撕裂）"));
		hint->add_theme_font_size_override("font_size", 8);
		hint->add_theme_color_override("font_color", Color(0.55f, 0.6f, 0.7f));
		hint->set_position(Vector2(150, 66 + SETTINGS_ROWS * SETTINGS_ROW_H));
		add_child(hint);
		_page_nodes.push_back(hint);
	}
	// 键位行说明
	if (_settings_sel == 6) {
		Label *hint = memnew(Label);
		hint->set_text(LOC("X 进入键位配置（移动/技能/消耗品栏改绑，持久化 keybinds.cfg）"));
		hint->add_theme_font_size_override("font_size", 8);
		hint->add_theme_color_override("font_color", Color(0.55f, 0.6f, 0.7f));
		hint->set_position(Vector2(150, 66 + SETTINGS_ROWS * SETTINGS_ROW_H));
		add_child(hint);
		_page_nodes.push_back(hint);
	}
}

void GameMenu::_handle_settings_input() {
	Input *input = Input::get_singleton();

	if (_keybind_open) { // 键位子页接管
		_handle_keybinds_input();
		return;
	}

	if (input->is_action_just_pressed("up")) {
		_settings_sel = (_settings_sel + SETTINGS_ROWS - 1) % SETTINGS_ROWS;
		_refresh_settings_page();
	}
	if (input->is_action_just_pressed("down")) {
		_settings_sel = (_settings_sel + 1) % SETTINGS_ROWS;
		_refresh_settings_page();
	}
	if (_settings_sel == 0) {
		if (input->is_action_just_pressed("left")) {
			_volume = CLAMP(_volume - 0.1f, 0.0f, 1.0f);
			_apply_volume(); _save_settings(); _refresh_settings_page();
		}
		if (input->is_action_just_pressed("right")) {
			_volume = CLAMP(_volume + 0.1f, 0.0f, 1.0f);
			_apply_volume(); _save_settings(); _refresh_settings_page();
		}
	}
	// Row 1: language toggle
	if (_settings_sel == 1) {
		if (input->is_action_just_pressed("left") || input->is_action_just_pressed("right") ||
			input->is_action_just_pressed("interact")) {
			Localization *loc = Localization::get_singleton();
			if (loc) {
				String cur = loc->get_language();
				loc->set_language(cur == "en" ? "zh" : "en");
				_refresh_settings_page();
			}
		}
		return;
	}
	// Row 2: window mode cycle
	if (_settings_sel == 2) {
		if (input->is_action_just_pressed("left") || input->is_action_just_pressed("right")) {
			int dir = input->is_action_just_pressed("left") ? -1 : 1;
			_window_mode_opt = (_window_mode_opt + dir + 3) % 3;
			_apply_display(); _save_settings(); _refresh_settings_page();
		}
		return;
	}

	// Row 3: 分辨率（原生分辨率，全窗口模式可调）
	if (_settings_sel == 3) {
		if (input->is_action_just_pressed("left") || input->is_action_just_pressed("right")) {
			int dir = input->is_action_just_pressed("left") ? -1 : 1;
			_fs_res_idx = (_fs_res_idx + dir + FS_RES_COUNT) % FS_RES_COUNT;
			_apply_display(); _save_settings(); _refresh_settings_page();
		}
		return;
	}

	// Row 4: 帧率上限（动态档：≤ 系统刷新率 + 无限）
	if (_settings_sel == 4) {
		if (input->is_action_just_pressed("left") || input->is_action_just_pressed("right")) {
			int dir = input->is_action_just_pressed("left") ? -1 : 1;
			int n = (int)_fps_opts.size();
			if (n > 0) {
				int idx = 0;
				for (int i = 0; i < n; i++) if (_fps_opts[i] == _max_fps) idx = i;
				idx = (idx + dir + n) % n;
				_max_fps = _fps_opts[idx];
			}
			_apply_fps(); _save_settings(); _refresh_settings_page();
		}
		return;
	}

	// Row 5: 垂直同步（关/开）
	if (_settings_sel == 5) {
		if (input->is_action_just_pressed("left") || input->is_action_just_pressed("right")) {
			_vsync = (_vsync + 1) % 2;
			_apply_vsync(); _save_settings(); _refresh_settings_page();
		}
		return;
	}
	if (input->is_action_just_pressed("interact")) {
		switch (_settings_sel) {
			case 0:
				_volume = CLAMP(_volume + 0.1f, 0.0f, 1.0f);
				_apply_volume(); _save_settings(); _refresh_settings_page();
				break;
			case 6:
				_enter_keybinds();
				break;
			case 7: {
				Node *gm = get_tree()->get_current_scene()->get_node_or_null(NodePath("GameManager"));
				if (gm) {
					gm->call("save_game", String("auto"));
					_saved_flash = 1.5f;
					_refresh_settings_page();
				}
				break;
			}
			case 8:
				get_tree()->quit();
				break;
		}
	}
}

void GameMenu::_apply_volume() {
	AudioServer *as = AudioServer::get_singleton();
	if (!as) return;
	as->set_bus_mute(0, _volume <= 0.001f);
	if (_volume > 0.001f) {
		as->set_bus_volume_db(0, Math::linear_to_db(_volume));
	}
}

void GameMenu::_apply_fps() {
	Engine::get_singleton()->set_max_fps(_max_fps);
}

void GameMenu::_apply_vsync() {
	DisplayServer *ds = DisplayServer::get_singleton();
	if (!ds) return;
	ds->window_set_vsync_mode(_vsync == 0 ? DisplayServer::VSYNC_DISABLED : DisplayServer::VSYNC_ENABLED);
}

// 帧率上限档按系统最高刷新率动态生成：常见档（60 起，≤ 刷新率）+ 系统上限 + 末尾 0（无限）。
void GameMenu::_build_fps_options() {
	_fps_opts.clear();
	int R = 60;
	DisplayServer *ds = DisplayServer::get_singleton();
	if (ds) {
		float rr = ds->screen_get_refresh_rate(0);
		if (rr > 1.0f) R = int(Math::round(rr));
	}
	// 默认 = 系统最高刷新率（未设置时）
	if (_max_fps < 0) _max_fps = R;
	static const int LADDER[] = { 60, 120, 144, 240, 360 };
	for (int f : LADDER) if (f <= R) _fps_opts.push_back(f);
	if (_fps_opts.empty() || _fps_opts.back() != R) _fps_opts.push_back(R);
	_fps_opts.push_back(0); // 无限（不锁帧）
	// 换显示器后旧上限可能不在档内 → 钳到系统上限
	if (_max_fps > 0) {
		bool found = false;
		for (int f : _fps_opts) if (f == _max_fps) found = true;
		if (!found) _max_fps = R;
	}
}

void GameMenu::_apply_display() {
	DisplayServer *ds = DisplayServer::get_singleton();
	if (!ds) return;
	// 原生分辨率档全窗口模式生效：窗口/无边框全屏=窗口尺寸（用户此后仍可自由拉伸）、
	// 独占全屏=显示模式（影响渲染精度）
	Vector2i r(FS_RES_PRESETS[_fs_res_idx][0], FS_RES_PRESETS[_fs_res_idx][1]);
	switch (_window_mode_opt) {
		case 0: // 窗口
			ds->window_set_mode(DisplayServer::WINDOW_MODE_WINDOWED);
			ds->window_set_flag(DisplayServer::WINDOW_FLAG_BORDERLESS, false);
			ds->window_set_size(r);
			break;
		case 1: // 无边框全屏（Godot 4 FULLSCREEN 即无边框全屏）
			ds->window_set_mode(DisplayServer::WINDOW_MODE_FULLSCREEN);
			ds->window_set_size(r);
			break;
		case 2: // 独占全屏：window size = 显示模式（原生分辨率，影响渲染精度）
			ds->window_set_mode(DisplayServer::WINDOW_MODE_EXCLUSIVE_FULLSCREEN);
			ds->window_set_size(r);
			break;
	}
	Window *wnd = get_tree() ? get_tree()->get_root() : nullptr;
	if (wnd) wnd->set_size(r);
	// 内部渲染比例固定 16:9（480×270），非 16:9 由 aspect=keep 居中黑边
	_apply_render_scale();
}

// 内部渲染分辨率固定 16:9（480×270）基准——与窗口大小完全解耦：
// 窗口只决定显示区域与分数放大倍率；非 16:9 比例由 project.godot aspect=keep 居中黑边。
void GameMenu::_apply_render_scale() {
	Window *wnd = get_tree() ? get_tree()->get_root() : nullptr;
	if (!wnd) return;
	wnd->set_content_scale_size(Vector2i(480, 270));
	// 缩放固定分数倍（fractional）——窗口/全屏填满无黑边（窗口尺寸=所选分辨率一致）；
	// 非 16:9 比例（3:2/4:3/16:10/21:9）仍由 aspect=keep 居中黑边兼容。
	wnd->set_content_scale_stretch(Window::CONTENT_SCALE_STRETCH_FRACTIONAL);
}


void GameMenu::_load_settings() {
	Ref<ConfigFile> cfg;
	cfg.instantiate();
	if (cfg->load("user://settings.cfg") == OK) {
		_volume = CLAMP(float(cfg->get_value("audio", "master_volume", 0.8f)), 0.0f, 1.0f);
		// 窗口模式档位迁移（旧 4 档→新 3 档）：0窗口 1无边框窗口→无边框全屏 2全屏→无边框全屏 3独占→独占
		int wm = int(cfg->get_value("display", "window_mode", 0));
		_window_mode_opt = wm <= 0 ? 0 : (wm >= 3 ? 2 : 1);
		_fs_res_idx = CLAMP(int(cfg->get_value("display", "res_idx", 2)), 0, FS_RES_COUNT - 1);
		_max_fps = CLAMP(int(cfg->get_value("display", "max_fps", -1)), -1, 1000);
		_vsync = CLAMP(int(cfg->get_value("display", "vsync", 1)), 0, 1);
		// 旧档 resolution_idx/resolution_custom/custom_w/custom_h/scale_mode/aspect_idx/fps_idx
		// 不再读取（存档重写时随新 ConfigFile 自动消失）
	}
}

void GameMenu::_save_settings() {
	Ref<ConfigFile> cfg;
	cfg.instantiate();
	cfg->set_value("audio", "master_volume", _volume);
	cfg->set_value("display", "window_mode", _window_mode_opt);
	cfg->set_value("display", "res_idx", _fs_res_idx);
	cfg->set_value("display", "max_fps", _max_fps);
	cfg->set_value("display", "vsync", _vsync);
	cfg->save("user://settings.cfg");
}

// ============================================================
// 键位配置子页（运行时 InputMap 改绑 + keybinds.cfg 持久化）
// ============================================================
// 可改绑动作表：移动/跳/冲刺/普攻/交互/打坐/威压/灵压/法宝页/洞天 + 12 技能槽 + 6 消耗品栏。
// 菜单自身 Q/E 翻页、ESC 关闭走 _input 原始键码，固定不可改绑；menu action 也不在表内。
// 布局 3 列 × 12 行（index = col*12 + row），末尾追加「恢复默认键位」虚拟行（index=KEYBIND_COUNT）。
struct KeybindRow { const char *action; const char *label; };
static const KeybindRow KEYBIND_ROWS[] = {
	// 第 1 列：通用
	{ "left", "左移" }, { "right", "右移" }, { "up", "向上/进门" }, { "down", "向下" },
	{ "jump", "跳跃/飞行" }, { "dash", "冲刺" }, { "attack", "普攻" }, { "interact", "交互/确认" },
	{ "cultivate", "打坐修炼" }, { "pressure_wei", "威压" }, { "pressure_lin", "灵压" }, { "artifact_page", "法宝页" },
	// 第 2 列：洞天 + 技能槽（QWERTY 上行 → ASDFGH 下行）
	{ "dongtian", "洞天" },
	{ "skill_q", "技能槽 Q" }, { "skill_w", "技能槽 W" }, { "skill_e", "技能槽 E" },
	{ "skill_r", "技能槽 R" }, { "skill_t", "技能槽 T" }, { "skill_y", "技能槽 Y" },
	{ "skill_a", "技能槽 A" }, { "skill_s", "技能槽 S" }, { "skill_d", "技能槽 D" },
	{ "skill_f", "技能槽 F" },
	// 第 3 列：技能槽 H + 消耗品栏
	{ "skill_g", "技能槽 G" }, { "skill_h", "技能槽 H" },
	{ "consume_1", "消耗品 1" }, { "consume_2", "消耗品 2" }, { "consume_3", "消耗品 3" },
	{ "consume_4", "消耗品 4" }, { "consume_5", "消耗品 5" }, { "consume_6", "消耗品 6" },
};
static const int KEYBIND_COUNT = (int)(sizeof(KEYBIND_ROWS) / sizeof(KEYBIND_ROWS[0])); // 32
static const int KEYBIND_COLS = 3;
static const int KEYBIND_COL_ROWS = 12; // 每列容量；第 3 列实际 8+1(恢复默认)=9 行
static int _keybind_col_rows(int p_col) {
	// 每列有效行数（末列含「恢复默认键位」行）
	int total = KEYBIND_COUNT + 1;
	int start = p_col * KEYBIND_COL_ROWS;
	int remaining = total - start;
	return remaining < KEYBIND_COL_ROWS ? remaining : KEYBIND_COL_ROWS;
}

// 默认绑定快照（首次进键位系统时从 InputMap 抓全量事件，必须先于 cfg 应用——
// GameMenu 每场景重建，泄漏式 static 指针保证全进程只快照一次且避开退出期析构）。
static std::map<String, Array> &keybind_defaults() {
	static std::map<String, Array> *s_defaults = new std::map<String, Array>();
	return *s_defaults;
}

static int32_t _key_event_physical(const Variant &p_ev) {
	Ref<InputEventKey> k = p_ev;
	if (k.is_null()) return 0;
	int32_t phys = (int32_t)k->get_physical_keycode();
	if (phys == 0) phys = (int32_t)k->get_keycode();
	return phys;
}

int32_t GameMenu::_keybind_first_physical(const String &p_action) const {
	InputMap *im = InputMap::get_singleton();
	if (!im || !im->has_action(p_action)) return 0;
	Array evs = im->action_get_events(p_action);
	for (int i = 0; i < evs.size(); i++) {
		int32_t phys = _key_event_physical(evs[i]);
		if (phys > 0) return phys;
	}
	return 0;
}

String GameMenu::_keybind_key_text(const String &p_action) const {
	InputMap *im = InputMap::get_singleton();
	if (!im || !im->has_action(p_action)) return TXT("—");
	Array evs = im->action_get_events(p_action);
	for (int i = 0; i < evs.size(); i++) {
		Ref<InputEventKey> k = evs[i];
		if (k.is_null()) continue;
		int32_t phys = _key_event_physical(evs[i]);
		String s = OS::get_singleton()->get_keycode_string((Key)phys);
		if (evs.size() > 1) s += TXT("+"); // 多事件（如 interact=Space+X）标 +，改绑后收敛为单键
		return s;
	}
	return TXT("—");
}

bool GameMenu::_keybind_is_default(const String &p_action) const {
	std::map<String, Array> &defs = keybind_defaults();
	auto it = defs.find(p_action);
	if (it == defs.end()) return true; // 未快照=非可改绑项
	Array cur = InputMap::get_singleton()->action_get_events(p_action);
	const Array &def = it->second;
	if (cur.size() != def.size()) return false;
	for (int i = 0; i < cur.size(); i++) {
		if (_key_event_physical(cur[i]) != _key_event_physical(def[i])) return false;
	}
	return true;
}

void GameMenu::_apply_keybind(const String &p_action, int32_t p_physical) {
	InputMap *im = InputMap::get_singleton();
	if (!im || !im->has_action(p_action) || p_physical <= 0) return;
	Ref<InputEventKey> ev;
	ev.instantiate();
	ev->set_physical_keycode((Key)p_physical);
	ev->set_keycode((Key)p_physical);
	im->action_erase_events(p_action);
	im->action_add_event(p_action, ev);
}

void GameMenu::_load_keybinds() {
	InputMap *im = InputMap::get_singleton();
	if (!im) return;
	std::map<String, Array> &defs = keybind_defaults();
	if (defs.empty()) { // 全进程只快照一次（须在应用 cfg 之前）
		for (int i = 0; i < KEYBIND_COUNT; i++) {
			String action = TXT(KEYBIND_ROWS[i].action);
			if (im->has_action(action))
				defs[action] = im->action_get_events(action).duplicate(true);
		}
	}
	Ref<ConfigFile> cfg;
	cfg.instantiate();
	if (cfg->load(TXT("user://keybinds.cfg")) != OK || !cfg->has_section(TXT("keybinds"))) return;
	PackedStringArray keys = cfg->get_section_keys(TXT("keybinds"));
	for (int i = 0; i < keys.size(); i++) {
		int32_t phys = (int32_t)int(cfg->get_value(TXT("keybinds"), keys[i], 0));
		_apply_keybind(keys[i], phys);
	}
}

void GameMenu::_save_keybinds() {
	// 只持久化与默认不同的覆盖项（未动过的多事件默认——如 interact=Space+X——不入档，
	// 读档应用不收敛其事件列表）
	Ref<ConfigFile> cfg;
	cfg.instantiate();
	for (int i = 0; i < KEYBIND_COUNT; i++) {
		String action = TXT(KEYBIND_ROWS[i].action);
		if (_keybind_is_default(action)) continue;
		int32_t phys = _keybind_first_physical(action);
		if (phys > 0) cfg->set_value(TXT("keybinds"), action, phys);
	}
	cfg->save("user://keybinds.cfg");
}

void GameMenu::_reset_keybinds() {
	InputMap *im = InputMap::get_singleton();
	if (!im) return;
	std::map<String, Array> &defs = keybind_defaults();
	for (int i = 0; i < KEYBIND_COUNT; i++) {
		String action = TXT(KEYBIND_ROWS[i].action);
		auto it = defs.find(action);
		if (it == defs.end() || !im->has_action(action)) continue;
		im->action_erase_events(action);
		for (int j = 0; j < it->second.size(); j++) {
			Ref<InputEvent> ev = it->second[j];
			if (ev.is_valid()) im->action_add_event(action, ev->duplicate());
		}
	}
	_save_keybinds(); // 全部回默认 → cfg 清空覆盖项
}

// 冲突检测：该物理键是否已被其他可改绑动作占用（占用则拒绑，不交换——
// 交换会让被占方静默失绑，拒绑语义更直白）
int GameMenu::_keybind_conflict_row(int p_row, int32_t p_physical) const {
	InputMap *im = InputMap::get_singleton();
	if (!im) return -1;
	for (int j = 0; j < KEYBIND_COUNT; j++) {
		if (j == p_row) continue;
		String action = TXT(KEYBIND_ROWS[j].action);
		if (!im->has_action(action)) continue;
		Array evs = im->action_get_events(action);
		for (int e = 0; e < evs.size(); e++) {
			if (_key_event_physical(evs[e]) == p_physical) return j;
		}
	}
	return -1;
}

void GameMenu::_capture_keybind(int32_t p_row, int32_t p_physical) {
	if (p_row < 0 || p_row >= KEYBIND_COUNT) { _keybind_capture = -1; return; }
	String key_name = OS::get_singleton()->get_keycode_string((Key)p_physical);
	int conflict = _keybind_conflict_row(p_row, p_physical);
	if (conflict >= 0) {
		_keybind_msg = LOC("按键 ") + key_name + LOC(" 已被「") + LOC(KEYBIND_ROWS[conflict].label) + LOC("」占用");
	} else {
		_apply_keybind(TXT(KEYBIND_ROWS[p_row].action), p_physical);
		_save_keybinds();
		_keybind_msg = LOC(KEYBIND_ROWS[p_row].label) + LOC(" 已改绑为 ") + key_name;
	}
	_keybind_msg_t = 2.5f;
	_keybind_capture = -1;
	_refresh_settings_page();
}

void GameMenu::_enter_keybinds() {
	_keybind_open = true;
	_keybind_sel = 0;
	_keybind_capture = -1;
	_keybind_msg = String();
	_keybind_msg_t = 0.0f;
	_refresh_settings_page();
	_set_hint(LOC("↑/↓←/→ 选择  X 改绑  ESC 返回  Q/E 切页"));
}

void GameMenu::_build_keybinds_page() {
	Label *title = memnew(Label);
	title->set_text(LOC("—— 键位 ——"));
	title->add_theme_font_size_override("font_size", 13);
	title->add_theme_color_override("font_color", Color(1.0f, 0.9f, 0.5f));
	title->set_position(Vector2(200, 30));
	add_child(title);
	_page_nodes.push_back(title);

	for (int i = 0; i <= KEYBIND_COUNT; i++) { // 含末尾「恢复默认键位」
		int col = i / KEYBIND_COL_ROWS;
		int row = i % KEYBIND_COL_ROWS;
		bool is_reset = (i == KEYBIND_COUNT);
		String text;
		Color c;
		if (is_reset) {
			text = LOC("恢复默认键位");
			c = Color(0.95f, 0.6f, 0.45f);
		} else {
			String key_text = (_keybind_capture == i) ? LOC("按下新键…") : _keybind_key_text(TXT(KEYBIND_ROWS[i].action));
			text = LOC(KEYBIND_ROWS[i].label) + LOC("  [") + key_text + LOC("]");
			c = Color(0.85f, 0.85f, 0.85f);
		}
		if (i == _keybind_sel) {
			text = LOC("▶ ") + text;
			c = (_keybind_capture == i) ? Color(0.55f, 0.85f, 1.0f) : Color(1.0f, 0.95f, 0.6f);
		} else {
			text = LOC("  ") + text;
		}
		Label *l = memnew(Label);
		l->set_text(text);
		l->add_theme_font_size_override("font_size", 8);
		l->add_theme_color_override("font_color", c);
		l->set_position(Vector2(28 + col * 152, 52 + row * 15));
		add_child(l);
		_page_nodes.push_back(l);
	}

	if (!_keybind_msg.is_empty()) {
		Label *msg = memnew(Label);
		msg->set_text(_keybind_msg);
		msg->add_theme_font_size_override("font_size", 8);
		msg->add_theme_color_override("font_color", Color(1.0f, 0.75f, 0.4f));
		msg->set_position(Vector2(28, 236));
		add_child(msg);
		_page_nodes.push_back(msg);
	}
}

void GameMenu::_handle_keybinds_input() {
	if (_keybind_capture >= 0) return; // 捕获期只认 _input 原始键
	Input *input = Input::get_singleton();

	int col = _keybind_sel / KEYBIND_COL_ROWS;
	int row = _keybind_sel % KEYBIND_COL_ROWS;
	int ncol = col, nrow = row;
	if (input->is_action_just_pressed("up"))    nrow = row > 0 ? row - 1 : 0;
	if (input->is_action_just_pressed("down"))  nrow = MIN(row + 1, _keybind_col_rows(col) - 1);
	if (input->is_action_just_pressed("left"))  ncol = col > 0 ? col - 1 : 0;
	if (input->is_action_just_pressed("right")) ncol = MIN(col + 1, KEYBIND_COLS - 1);
	if (ncol != col) nrow = MIN(nrow, _keybind_col_rows(ncol) - 1); // 换列钳制行
	int nsel = ncol * KEYBIND_COL_ROWS + nrow;
	if (nsel != _keybind_sel) {
		_keybind_sel = nsel;
		_refresh_settings_page();
	}

	if (input->is_action_just_pressed("interact")) {
		if (_keybind_sel == KEYBIND_COUNT) {
			_reset_keybinds();
			_keybind_msg = LOC("已恢复默认键位");
			_keybind_msg_t = 2.5f;
			_refresh_settings_page();
		} else {
			_keybind_capture = _keybind_sel;
			_refresh_settings_page();
		}
	}
}

void GameMenu::reload_keybinds() {
	_load_keybinds();
}

void GameMenu::_on_language_changed(const String &p_locale) {
	// 刷新页签条文字
	for (int i = 0; i < PAGE_COUNT; i++) {
		_tab_labels[i]->set_text(LOC(TAB_NAMES[i]));
	}
	// 若菜单打开，重建当前页
	if (_open) {
		_rebuild_page();
	}
}

// ============================================================
// 输入轮询
// ============================================================

void GameMenu::_process(double p_delta) {
	Input *input = Input::get_singleton();

	// 启动首帧（主循环窗口就绪后）应用显示设置——_ready 阶段窗口可能未完全创建，
	// window_set_size/mode 会被引擎初始化覆盖，导致启动时分辨率/窗口模式不生效
	if (!_startup_applied) {
		_startup_applied = true;
		_build_fps_options();
		_apply_display();
		_apply_fps();
		_apply_vsync();
	}
	if (!_open) {
		if (input->is_action_just_pressed("menu")) {
			// 储物面板打开时 ESC 归它处理（关面板），菜单不抢
			Node *scene = get_tree()->get_current_scene();
			StoragePanel *sp = scene ? Object::cast_to<StoragePanel>(scene->find_child("StoragePanel", true, false)) : nullptr;
			if (sp && sp->is_open())
				return;
			// 丹房面板（洞天 GDScript 面板）打开时 ESC 同样归它处理
			Node *pp = scene ? scene->find_child("PillLabPanel", true, false) : nullptr;
			if (pp && pp->has_method("is_open") && bool(pp->call("is_open")))
				return;
			// 云游阵驾云面板打开时 ESC 归它处理
			Node *tp = scene ? scene->find_child("TeleportPanel", true, false) : nullptr;
			if (tp && tp->has_method("is_open") && bool(tp->call("is_open")))
				return;
			_open_menu(_page); // 记住上次页
			return;
		}
		return;
	}

	if (_saved_flash > 0.0f) {
		_saved_flash -= float(p_delta);
		if (_saved_flash <= 0.0f && _page == PAGE_SETTINGS) {
			_refresh_settings_page();
		}
	}

	if (_forge_msg_t > 0.0f) {
			_forge_msg_t -= float(p_delta);
			if (_forge_msg_t <= 0.0f && _page == PAGE_ALCHEMY) {
				_forge_msg = String();
				_rebuild_page();
			}
		}

		if (_alchemy_msg_t > 0.0f) {
		_alchemy_msg_t -= float(p_delta);
		if (_alchemy_msg_t <= 0.0f && _page == PAGE_ALCHEMY) {
			_alchemy_msg = String();
			_rebuild_page();
		}
	}

	if (_skill_msg_t > 0.0f) {
		_skill_msg_t -= float(p_delta);
		if (_skill_msg_t <= 0.0f && _page == PAGE_SKILL) {
			_skill_msg = String();
			_rebuild_page();
		}
	}

	if (_artifact_msg_t > 0.0f) {
		_artifact_msg_t -= float(p_delta);
		if (_artifact_msg_t <= 0.0f && _page == PAGE_ARTIFACT) {
			_artifact_msg = String();
			_rebuild_page();
		}
	}

	if (_sect_msg_t > 0.0f) {
		_sect_msg_t -= float(p_delta);
		if (_sect_msg_t <= 0.0f && _page == PAGE_SECT) {
			_sect_msg = String();
			_rebuild_page();
		}
	}

	if (_travel_msg_t > 0.0f) {
		_travel_msg_t -= float(p_delta);
		if (_travel_msg_t <= 0.0f && _page == PAGE_TRAVEL) {
			_travel_msg = String();
			_rebuild_page();
		}
	}

	if (_bestiary_msg_t > 0.0f) {
		_bestiary_msg_t -= float(p_delta);
		if (_bestiary_msg_t <= 0.0f && _page == PAGE_BESTIARY) {
			_bestiary_msg = String();
			_rebuild_page();
		}
	}

	if (_keybind_msg_t > 0.0f) {
		_keybind_msg_t -= float(p_delta);
		if (_keybind_msg_t <= 0.0f && _page == PAGE_SETTINGS && _keybind_open) {
			_keybind_msg = String();
			_refresh_settings_page();
		}
	}

	if (input->is_action_just_pressed("menu")) {
		if (_keybind_open) {
			if (_keybind_capture >= 0) {
				// 捕获期的 ESC（合成 action 路径）：取消捕获，不退层
				_keybind_capture = -1;
				_refresh_settings_page();
			} else if (_keybind_cancel_frame != Engine::get_singleton()->get_process_frames()) {
				// 普通 ESC：退回设置页（取消捕获当帧的 ESC 已被 _input 消费，不再退层）
				_keybind_open = false;
				_refresh_settings_page();
				_set_hint(LOC("Q/E 切换页  ↑/↓ 选择  ←/→ 调节  X 确认  ESC 关闭"));
			}
			return;
		}
		_close_menu();
		return;
	}
	// 翻页严格只用 Q/E（_input 处理）；←/→ 保留给各页内部横向导航，不被顶部拦截

	switch (_page) {
		case PAGE_INVENTORY:
			if (input->is_action_just_pressed("up"))    _inv_panel->ext_navigate(-1);
			if (input->is_action_just_pressed("down"))  _inv_panel->ext_navigate(+1);
			if (input->is_action_just_pressed("left"))  _inv_panel->ext_navigate_h(-1);
			if (input->is_action_just_pressed("right")) _inv_panel->ext_navigate_h(+1);
			if (input->is_action_just_pressed("interact")) _inv_panel->ext_use();
			break;
		case PAGE_ALCHEMY:
			_handle_forge_input();
			break;
		case PAGE_SKILL:
			_handle_skill_input();
			break;
		case PAGE_ARTIFACT:
			_handle_artifact_input();
			break;
		case PAGE_SECT:
			_handle_sect_input();
			break;
		case PAGE_TRAVEL:
			_handle_travel_input();
			break;
		case PAGE_QUEST:
			_handle_quest_input();
			break;
		case PAGE_SETTINGS:
			_handle_settings_input();
			break;
		case PAGE_BESTIARY:
			_handle_bestiary_input();
			break;
		default:
			break;
	}
}

} // namespace godot
