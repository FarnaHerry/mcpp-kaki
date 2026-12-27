module;
#include "../utils/text.h"
#include "../nodes/player.h"
#include "../nodes/enemy.h"
#include <godot_cpp/classes/collision_shape2d.hpp>
#include <godot_cpp/classes/color_rect.hpp>
#include <godot_cpp/classes/control.hpp>
#include <godot_cpp/classes/font.hpp>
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


#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/classes/scene_tree.hpp>
#include <godot_cpp/classes/window.hpp>
#include <godot_cpp/classes/input_event_key.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

module mcpp_kaki.nodes;
import mcpp_kaki.combat;
import mcpp_kaki.core;
import mcpp_kaki.cultivation;
import mcpp_kaki.inventory;
import mcpp_kaki.utils;
namespace godot {

// 寿元显示：负值 = 无限（天尊，跳出五行）→ "∞"（查簿 overlay 仍用）
static String _lifespan_txt(int p_lifespan) {
    if (p_lifespan < 0)
        return TXT("∞");
    return String::num_int64(p_lifespan);
}

// Layout constants (480×270 viewport)
static constexpr float BAR_WIDTH = 120.0f;
static constexpr float BAR_HEIGHT = 11.0f;
static constexpr float BAR_X = 8.0f;
// 左下角竖排（_layout_left_column）：生命→灵力→[法则·化神起显示]→修为→饱食→境界（寿元移个人信息页）
static constexpr float HEALTH_BAR_Y = 6.0f;
static constexpr float ENERGY_BAR_Y = 24.0f; // 灵力（法力）
static constexpr float LAW_BAR_Y = 42.0f;    // 法则（化神解锁后显示；隐藏时下方元素上移补位）
static constexpr float XP_BAR_Y = 42.0f;     // 修为经验（百分比，法则隐藏时紧贴灵力）
static constexpr float FULLNESS_BAR_Y = 60.0f;
static constexpr float REALM_LABEL_Y = 78.0f;
static constexpr float ROW_STEP = 13.0f;     // 条高11+间距2
static constexpr int FONT_SIZE_XS = 8;
static constexpr int FONT_SIZE_MD = 12;
static constexpr int FONT_SIZE_LG = 18;

void GameHUD::_bind_methods() {
    ClassDB::bind_method(D_METHOD("on_player_health_changed", "current", "max"),
                         &GameHUD::on_player_health_changed);
    ClassDB::bind_method(D_METHOD("on_buffs_changed", "active"), &GameHUD::on_buffs_changed);
    ClassDB::bind_method(D_METHOD("on_continent_changed", "id", "name"), &GameHUD::on_continent_changed);
    ClassDB::bind_method(D_METHOD("on_dongtian_entered"), &GameHUD::on_dongtian_entered);
    ClassDB::bind_method(D_METHOD("on_dongtian_exited"), &GameHUD::on_dongtian_exited);
    ClassDB::bind_method(D_METHOD("on_ledger_inspect", "data", "show"), &GameHUD::on_ledger_inspect);
    ClassDB::bind_method(D_METHOD("on_fullness_changed", "current", "max"), &GameHUD::on_fullness_changed);
    ClassDB::bind_method(D_METHOD("on_bigu_changed", "bigu"), &GameHUD::on_bigu_changed);
    ClassDB::bind_method(D_METHOD("_on_item_picked_up", "item_id", "qty"), &GameHUD::_on_item_picked_up);
    ClassDB::bind_method(D_METHOD("on_spiritual_energy_changed", "current", "max", "progress"),
                         &GameHUD::on_spiritual_energy_changed);
    ClassDB::bind_method(D_METHOD("on_mana_changed", "current", "max"),
                         &GameHUD::on_mana_changed);
    ClassDB::bind_method(D_METHOD("on_realm_changed", "old_realm", "new_realm", "realm_name"),
                         &GameHUD::on_realm_changed);
    ClassDB::bind_method(D_METHOD("on_combo_changed", "count"), &GameHUD::on_combo_changed);
    ClassDB::bind_method(D_METHOD("on_combo_ended", "final_count"), &GameHUD::on_combo_ended);
    ClassDB::bind_method(D_METHOD("on_interaction_prompt", "text", "show"),
                         &GameHUD::on_interaction_prompt);
    ClassDB::bind_method(D_METHOD("on_player_died"), &GameHUD::on_player_died);
    ClassDB::bind_method(D_METHOD("on_player_respawned"), &GameHUD::on_player_respawned);
    ClassDB::bind_method(D_METHOD("on_boss_fight_update", "name", "current", "max"),
                         &GameHUD::on_boss_fight_update);
    ClassDB::bind_method(D_METHOD("on_boss_fight_ended", "name"), &GameHUD::on_boss_fight_ended);
    ClassDB::bind_method(D_METHOD("is_boss_bar_visible"), &GameHUD::is_boss_bar_visible);
    ClassDB::bind_method(D_METHOD("get_boss_bar_name"), &GameHUD::get_boss_bar_name);
    ClassDB::bind_method(D_METHOD("get_boss_bar_count"), &GameHUD::get_boss_bar_count);
    ClassDB::bind_method(D_METHOD("set_hud_visible", "visible"), &GameHUD::set_hud_visible);
    ClassDB::bind_method(D_METHOD("is_hud_visible"), &GameHUD::is_hud_visible);
    ClassDB::bind_method(D_METHOD("set_all_visible", "visible"), &GameHUD::set_all_visible);
}

void GameHUD::_ready() {
    if (Engine::get_singleton()->is_editor_hint())
        return;

    set_layer(100); // Topmost UI layer

    _create_health_bar();
    _create_energy_bar();
    _create_xp_bar();
    _create_realm_label();
    _create_jiyuan_label();
    _create_combo_label();
    _create_interact_prompt();
    _create_death_overlay();
    _create_skill_bar();
    _create_consumable_bar();
    _create_law_bar();
	_create_pressure_indicators();
	_create_ledger_overlay();
	_create_fullness_bar();
	_create_pickup_notify();

    // Buff 图标行（生命条下方小行，紧邻 BuffLabel 左侧）
    _buff_icon_row = memnew(Control);
    _buff_icon_row->set_name("BuffIconRow");
    _buff_icon_row->set_position(Vector2(BAR_X, XP_BAR_Y + BAR_HEIGHT + 1.0f));
    _buff_icon_row->set_mouse_filter(Control::MOUSE_FILTER_IGNORE);
    _buff_icon_row->set_visible(false);
    add_child(_buff_icon_row);

    // Buff 行（生命条下方小行）
    _buff_label = memnew(Label);
    _buff_label->set_name("BuffLabel");
    _buff_label->set_position(Vector2(8.0f, XP_BAR_Y + BAR_HEIGHT + 2.0f)); // y 由 _layout_left_column 接管
    _buff_label->add_theme_font_size_override("font_size", 8);
    _buff_label->add_theme_color_override("font_color", Color(0.7f, 0.9f, 1.0f, 1.0f));
    _buff_label->set_visible(false);
    add_child(_buff_label);
    // Boss 血条惰性创建（多 Boss 同场时按名动态增删）

    // 首帧布局：不等 _process → _sync_viewport（_vw/_vh 初始为 0，首帧必定触发重排）
    _vw = 0.0f;
    _vh = 0.0f;

    // 洲名横幅（进入新洲时大字淡入淡出，屏幕正中央显示）
    _continent_label = memnew(Label);
    _continent_label->set_position(Vector2(0, 120.0f));
    _continent_label->set_size(Vector2(480, 60));
    _continent_label->set_horizontal_alignment(HorizontalAlignment::HORIZONTAL_ALIGNMENT_CENTER);
    _continent_label->set_vertical_alignment(VerticalAlignment::VERTICAL_ALIGNMENT_CENTER);
    _continent_label->add_theme_font_size_override("font_size", 18);
    _continent_label->add_theme_color_override("font_color", Color(1.0f, 0.92f, 0.6f, 1.0f));
    _continent_label->add_theme_color_override("font_outline_color", Color(0, 0, 0, 0.9f));
    _continent_label->add_theme_constant_override("outline_size", 4);
    _continent_label->set_visible(false);
    add_child(_continent_label);

    set_process_unhandled_input(true);
    set_process(true); // 技能栏冷却轮询

    // 首帧立即布局
    _vw = 480.0f;
    _vh = 270.0f;
    _layout_left_column();
    _layout_consumable_bar();
    _layout_skill_bar();

    // Connect to SignalBus
    SignalBus *bus = SignalBus::get_singleton();
    if (bus) {
        bus->connect("player_health_changed", Callable(this, "on_player_health_changed"));
        bus->connect("spiritual_energy_changed", Callable(this, "on_spiritual_energy_changed"));
        bus->connect("mana_changed", Callable(this, "on_mana_changed"));
        bus->connect("realm_changed", Callable(this, "on_realm_changed"));
        bus->connect("combo_changed", Callable(this, "on_combo_changed"));
        bus->connect("combo_ended", Callable(this, "on_combo_ended"));
        bus->connect("interaction_prompt", Callable(this, "on_interaction_prompt"));
        bus->connect("item_picked_up", Callable(this, "_on_item_picked_up"));
        bus->connect("player_died", Callable(this, "on_player_died"));
        bus->connect("boss_fight_update", Callable(this, "on_boss_fight_update"));
        bus->connect("boss_fight_ended", Callable(this, "on_boss_fight_ended"));
        bus->connect("player_respawned", Callable(this, "on_player_respawned"));
        bus->connect("buffs_changed", Callable(this, "on_buffs_changed"));
        bus->connect("continent_changed", Callable(this, "on_continent_changed"));
        bus->connect("dongtian_entered", Callable(this, "on_dongtian_entered"));
        bus->connect("dongtian_exited", Callable(this, "on_dongtian_exited"));
        bus->connect("ledger_inspect_requested", Callable(this, "on_ledger_inspect"));
        bus->connect("fullness_changed", Callable(this, "on_fullness_changed"));
        bus->connect("bigu_changed", Callable(this, "on_bigu_changed"));
	        bus->connect("language_changed", Callable(this, "_on_language_changed"));
    }
}

// ============================================================
// Health Bar
// ============================================================

// Shared builder: one bar (bg + fill + centered in-bar value text)
static void _build_bar(CanvasLayer *p_parent, float p_y, const Color &p_fill_color,
                       ColorRect *&r_bg, ColorRect *&r_fill, Label *&r_label,
                       const String &p_initial_text) {
    r_bg = memnew(ColorRect);
    r_bg->set_position(Vector2(BAR_X, p_y));
    r_bg->set_size(Vector2(BAR_WIDTH, BAR_HEIGHT));
    r_bg->set_color(Color(0.15f, 0.15f, 0.15f, 0.8f));
    p_parent->add_child(r_bg);

    r_fill = memnew(ColorRect);
    r_fill->set_position(Vector2(BAR_X, p_y));
    r_fill->set_size(Vector2(BAR_WIDTH, BAR_HEIGHT));
    r_fill->set_color(p_fill_color);
    p_parent->add_child(r_fill);

    // Value text drawn inside the bar — removed per user request (bar-only, no text)
    r_label = memnew(Label);
    r_label->set_position(Vector2(BAR_X, p_y - 3.0f));
    r_label->set_size(Vector2(BAR_WIDTH, BAR_HEIGHT));
    r_label->add_theme_font_size_override("font_size", FONT_SIZE_XS);
    r_label->add_theme_color_override("font_color", Color(1, 1, 1, 1));
    r_label->add_theme_color_override("font_outline_color", Color(0, 0, 0, 0.9f));
    r_label->add_theme_constant_override("outline_size", 0);
    r_label->set_horizontal_alignment(HorizontalAlignment::HORIZONTAL_ALIGNMENT_CENTER);
    r_label->set_vertical_alignment(VerticalAlignment::VERTICAL_ALIGNMENT_CENTER);
    r_label->set_clip_text(true);
    r_label->set_text(p_initial_text);
    r_label->set_visible(false);
    p_parent->add_child(r_label);
}

void GameHUD::_create_health_bar() {
    _build_bar(this, HEALTH_BAR_Y, _health_color,
               _health_bg, _health_fill, _health_label, LOC("生命 100/100"));
    _health_bg->set_name("HealthBg");
    _health_fill->set_name("HealthFill");
    _health_label->set_name("HealthLabel");
}

void GameHUD::_create_energy_bar() {
    _build_bar(this, ENERGY_BAR_Y, _energy_color,
               _energy_bg, _energy_fill, _energy_label, LOC("灵力 0/0"));
    _energy_bg->set_name("ManaBg");
    _energy_fill->set_name("ManaFill");
    _energy_label->set_name("ManaLabel");
    _energy_fill->set_size(Vector2(0, BAR_HEIGHT)); // starts empty
}

void GameHUD::_create_xp_bar() {
    // 修为经验：左下角圆形水纹注入（两个 Polygon2D：圆底 + 圆形水位片）
    const float R = 16.0f; // 半径
    PackedVector2Array circle_verts;
    for (int i = 0; i < 64; i++) {
        float a = 2.0f * godot::Math::PI * (float)i / 64.0f;
        circle_verts.append(Vector2(R + cos(a) * R, R + sin(a) * R));
    }

    // 圆底（半透明深色）
    Polygon2D *bg = memnew(Polygon2D);
    bg->set_name("XpBg");
    bg->set_position(Vector2(BAR_X, 0));
    bg->set_polygon(circle_verts);
    bg->set_color(Color(0.15f, 0.15f, 0.15f, 0.85f));
    add_child(bg);
    _xp_bg = bg;

    // 水位（初始空：退化为单点零面积）
    Polygon2D *fill = memnew(Polygon2D);
    fill->set_name("XpFill");
    fill->set_position(Vector2(BAR_X, 0));
    fill->set_color(Color(0.9f, 0.75f, 0.2f, 0.95f));
    PackedVector2Array empty;
    empty.append(Vector2(R, R));
    fill->set_polygon(empty);
    add_child(fill);
    _xp_fill = fill;

    // 百分比文字（盖在中心，方形 ColorRect 底框仅作排版锚点）
    _xp_label = memnew(Label);
    _xp_label->set_name("XpLabel");
    _xp_label->set_position(Vector2(BAR_X + 2, 8.0f));
    _xp_label->set_size(Vector2(28.0f, 16.0f));
    _xp_label->add_theme_font_size_override("font_size", FONT_SIZE_XS);
    _xp_label->add_theme_color_override("font_color", Color(1, 1, 1, 1));
    _xp_label->add_theme_color_override("font_outline_color", Color(0, 0, 0, 0.9f));
    _xp_label->add_theme_constant_override("outline_size", 1);
    _xp_label->set_horizontal_alignment(HorizontalAlignment::HORIZONTAL_ALIGNMENT_CENTER);
    _xp_label->set_vertical_alignment(VerticalAlignment::VERTICAL_ALIGNMENT_CENTER);
    _xp_label->set_text(LOC("0%"));
    add_child(_xp_label);
}

void GameHUD::_create_fullness_bar() {
    _build_bar(this, FULLNESS_BAR_Y, _fullness_color,
               _fullness_bg, _fullness_fill, _fullness_label, LOC("饱食 100/100"));
    _fullness_bg->set_name("FullnessBg");
    _fullness_fill->set_name("FullnessFill");
    _fullness_label->set_name("FullnessLabel");
}

// ============================================================
// Realm Label
// ============================================================

void GameHUD::_create_realm_label() {
    _realm_label = memnew(Label);
    _realm_label->set_name("RealmLabel");
    _realm_label->set_position(Vector2(BAR_X, REALM_LABEL_Y));
    _realm_label->add_theme_font_size_override("font_size", FONT_SIZE_MD);
    _realm_label->add_theme_color_override("font_color", Color(1.0f, 0.85f, 0.3f, 1));
    _realm_label->set_text(LOC("凡人"));
    add_child(_realm_label);
}

void GameHUD::_create_jiyuan_label() {
    _jiyuan_label = memnew(Label);
    _jiyuan_label->set_name("JiyuanLabel");
    _jiyuan_label->set_position(Vector2(BAR_X + 170.0f, REALM_LABEL_Y + 4.0f));
    _jiyuan_label->add_theme_font_size_override("font_size", FONT_SIZE_XS);
    _jiyuan_label->add_theme_color_override("font_color", Color(1.0f, 0.95f, 0.4f, 1));
    _jiyuan_label->add_theme_color_override("font_outline_color", Color(0, 0, 0, 0.9f));
    _jiyuan_label->add_theme_constant_override("outline_size", 2);
    _jiyuan_label->set_text(LOC("机缘已至 [L]"));
    _jiyuan_label->set_visible(false);
    add_child(_jiyuan_label);
}

void GameHUD::_create_ledger_overlay() {
    // 查生死簿 overlay（判官 X 触发）：半透明底 + 5 行
    _ledger_overlay = memnew(ColorRect);
    _ledger_overlay->set_name("LedgerOverlay");
    _ledger_overlay->set_position(Vector2(120, 58));
    _ledger_overlay->set_size(Vector2(240, 116));
    _ledger_overlay->set_color(Color(0.05f, 0.05f, 0.12f, 0.92f));
    _ledger_overlay->set_visible(false);
    add_child(_ledger_overlay);

    static const float LINE_Y[5] = { 10.0f, 26.0f, 42.0f, 58.0f, 74.0f };
    for (int i = 0; i < 5; i++) {
        Label *l = memnew(Label);
        l->set_position(Vector2(8, LINE_Y[i]));
        l->add_theme_font_size_override("font_size", FONT_SIZE_XS);
        l->add_theme_color_override("font_color", Color(0.9f, 0.9f, 0.95f, 1));
        _ledger_overlay->add_child(l);
        _ledger_lines.push_back(l);
    }
}

// ============================================================
// Combo Counter
// ============================================================

void GameHUD::_create_combo_label() {
    _combo_label = memnew(Label);
    _combo_label->set_name("ComboLabel");
    _combo_label->set_position(Vector2(380, 130)); // mid-right, clear of telemetry
    _combo_label->add_theme_font_size_override("font_size", FONT_SIZE_LG);
    _combo_label->add_theme_color_override("font_color", Color(1.0f, 0.6f, 0.1f, 1));
    _combo_label->set_visible(false);
    _combo_label->set_horizontal_alignment(HorizontalAlignment::HORIZONTAL_ALIGNMENT_RIGHT);
    add_child(_combo_label);
}

// ============================================================
// Interaction Prompt
// ============================================================

void GameHUD::_create_interact_prompt() {
    _interact_label = memnew(Label);
    _interact_label->set_name("InteractLabel");
    _interact_label->set_position(Vector2(0, 230));
    _interact_label->set_size(Vector2(480, 30));
    _interact_label->add_theme_font_size_override("font_size", FONT_SIZE_MD);
    _interact_label->add_theme_color_override("font_color", Color(1.0f, 0.95f, 0.5f, 1));
    _interact_label->set_horizontal_alignment(HorizontalAlignment::HORIZONTAL_ALIGNMENT_CENTER);
    _interact_label->set_visible(false);
    add_child(_interact_label);
}

// ============================================================
// Death Overlay
// ============================================================

void GameHUD::_create_death_overlay() {
    _death_overlay = memnew(ColorRect);
    _death_overlay->set_name("DeathOverlay");
    _death_overlay->set_position(Vector2(0, 0));
    _death_overlay->set_size(Vector2(480, 270));
    _death_overlay->set_color(Color(1, 0.05f, 0.05f, 0.3f));
    _death_overlay->set_visible(false);
    add_child(_death_overlay);
}

// ============================================================
// 底部技能/法宝栏（占位）
// ============================================================

void GameHUD::_create_skill_bar() {
    // QWERTY+ASDFGH 12 技能槽，两排紧凑居中：上行 QWERTY(slot 0..5) / 下行 ASDFGH(slot 6..11)。
    // 槽内填技能名首字 + 冷却秒数；空槽显 ·，锁定显 ×，渡劫次要法宝灰显。
    struct SlotSpec { const char *key; Color tint; };
    static const Color WU(0.55f, 0.25f, 0.20f, 0.85f);   // 武技 红棕
    static const Color FA(0.20f, 0.35f, 0.60f, 0.85f);   // 法术 蓝
    static const Color SHEN(0.40f, 0.20f, 0.55f, 0.85f); // 神通 紫
    static const Color XIAN(0.60f, 0.55f, 0.25f, 0.85f); // 仙法 金
    // 12 槽按 slot 索引：Q W E R T Y / A S D F G H
    static const SlotSpec SLOTS[12] = {
        { "Q", WU }, { "W", WU }, { "E", FA }, { "R", FA }, { "T", SHEN }, { "Y", XIAN }, // 上行
        { "A", WU }, { "S", WU }, { "D", FA }, { "F", FA }, { "G", SHEN }, { "H", SHEN }, // 下行
    };
    const float SLOT_W = 20.0f; // 槽尺寸（位置由 _layout_skill_bar() 统一锚定，渲染比例自适应）
    const int N = 12;

    for (int i = 0; i < N; i++) {
        float x = 0.0f, y = 0.0f;

        ColorRect *slot = memnew(ColorRect);
        slot->set_position(Vector2(x, y));
        slot->set_size(Vector2(SLOT_W, SLOT_W));
        slot->set_color(SLOTS[i].tint);
        add_child(slot);
        _skill_bar_nodes.push_back(slot);

        TextureRect *icon = memnew(TextureRect);
        icon->set_name(TXT("SkillIcon") + String::num_int64(i));
        icon->set_position(Vector2(2.0f, 2.0f));
        icon->set_size(Vector2(16.0f, 16.0f));
        icon->set_expand_mode(TextureRect::EXPAND_IGNORE_SIZE);
        icon->set_stretch_mode(TextureRect::STRETCH_KEEP_ASPECT_CENTERED);
        icon->set_mouse_filter(Control::MOUSE_FILTER_IGNORE);
        icon->set_visible(false);
        slot->add_child(icon);
        _skill_icon_rects.push_back(icon);
        _skill_icon_paths.push_back(String());

        Label *key = memnew(Label);
        key->set_text(SLOTS[i].key); // ASCII 键名无需 TXT
        key->add_theme_font_size_override("font_size", 8);
        key->add_theme_color_override("font_color", Color(0.75f, 0.75f, 0.75f, 0.9f));
        key->add_theme_color_override("font_outline_color", Color(0.0f, 0.0f, 0.0f, 0.85f));
        key->add_theme_constant_override("outline_size", 1);
        key->set_position(Vector2(x + 1, y + 1));
        add_child(key);
        _skill_bar_nodes.push_back(key);

        // 技能名（槽中央，有图标时隐藏，空槽显示 ·，无图标时退回首字）
        Label *name = memnew(Label);
        name->set_text(LOC("·"));
        name->add_theme_font_size_override("font_size", 8);
        name->add_theme_color_override("font_color", Color(1.0f, 1.0f, 1.0f, 0.95f));
        name->set_position(Vector2(x + 6, y + 7));
        add_child(name);
        _skill_bar_nodes.push_back(name);
        _skill_name_labels.push_back(name);

        // 冷却剩余秒（槽右下角，仅冷却中显示）
        Label *cd = memnew(Label);
        cd->set_text("");
        cd->add_theme_font_size_override("font_size", 7);
        cd->add_theme_color_override("font_color", Color(1.0f, 0.9f, 0.4f, 0.95f));
        cd->add_theme_color_override("font_outline_color", Color(0.0f, 0.0f, 0.0f, 0.85f));
        cd->add_theme_constant_override("outline_size", 1);
        cd->set_position(Vector2(x + 10, y + 12));
        add_child(cd);
        _skill_bar_nodes.push_back(cd);
        _skill_cd_labels.push_back(cd);
    }

    // 法宝页徽标（B 切换；仅法宝页显示）
    _page_badge = memnew(Label);
    _page_badge->set_text(LOC("法宝页 [B 返回]"));
    _page_badge->add_theme_font_size_override("font_size", 8);
    _page_badge->add_theme_color_override("font_color", Color(1.0f, 0.85f, 0.4f, 0.95f));
    _page_badge->set_position(Vector2(0, 0)); // _layout_skill_bar() 接管
    _page_badge->set_visible(false);
    add_child(_page_badge);
    _skill_bar_nodes.push_back(_page_badge);
    _layout_skill_bar();
}

// ============================================================
// 拾取提示（屏幕右侧中，最多 6 条，自上而下滚动；每条 2.5s 自消）
// ============================================================

void GameHUD::_create_pickup_notify() {
    _pickup_color = Color(1.0f, 0.92f, 0.55f, 1.0f);
    _pickup_scroll_t = 1.5f; // 首条保留 1.5s 再开始滚动
}

Label *GameHUD::_spawn_pickup_label(const String &p_text) {
    Label *l = memnew(Label);
    l->set_position(Vector2(_vw - 200.0f, 100.0f));
    l->set_size(Vector2(190.0f, 16.0f));
    l->add_theme_font_size_override("font_size", FONT_SIZE_MD);
    l->add_theme_color_override("font_color", _pickup_color);
    l->add_theme_color_override("font_outline_color", Color(0, 0, 0, 0.9f));
    l->add_theme_constant_override("outline_size", 2);
    l->set_horizontal_alignment(HorizontalAlignment::HORIZONTAL_ALIGNMENT_RIGHT);
    l->set_text(p_text);
    l->set_visible(true); // 创建即显示（此前滑入逻辑有遗漏：新标签未 set_visible(true) 同步）
    add_child(l);
    _pickup_labels.push_back(l);
    return l;
}

void GameHUD::_layout_pickup_notify() {
    // 右侧中间：x 右缘贴边，y 中心锚定；全部标签按顺序纵排
    float x = _vw - 200.0f;
    float base_y = _vh * 0.5f - 60.0f;
    for (int i = 0; i < (int)_pickup_labels.size(); i++) {
        _pickup_labels[i]->set_position(Vector2(x, base_y + (float)i * 18.0f - _pickup_scroll));
    }
}

void GameHUD::_on_item_picked_up(const String &p_item_id, int p_qty) {
    String name = p_item_id;
    ItemDatabase *db = ItemDatabase::get_singleton();
    if (db) {
        const Item *def = db->get_item(p_item_id);
        if (def) name = LOC(def->name);
    }
    String text;
    if (p_qty > 1)
        text = LOC("获得 ") + name + " ×" + String::num_int64(p_qty);
    else
        text = LOC("获得 ") + name;
    Label *l = _spawn_pickup_label(text);
    // 最多 5 条，超出则移除最旧（队首）的
    while (_pickup_labels.size() > 5) {
        Label *oldest = _pickup_labels.front();
        oldest->queue_free();
        _pickup_labels.erase(_pickup_labels.begin());
    }
    // 新条目出现在队列末尾（最下）
    _layout_pickup_notify();
}

void GameHUD::_update_pickup(float p_delta) {
    if (_pickup_labels.empty())
        return;
    // 自动滚动节拍：每 1.5s 上移 18px（滚动栏效果）
    _pickup_scroll_t -= (float)p_delta;
    if (_pickup_scroll_t <= 0.0f) {
        _pickup_scroll_t = 1.5f;
        _pickup_scroll += 18.0f;
    }
    // 超出可视区（太长）的底部条目淡出并移除
    const float base_y = _vh * 0.5f - 60.0f;
    while (!_pickup_labels.empty()) {
        Label *l = _pickup_labels.back();
        float y = base_y + (float)(_pickup_labels.size() - 1) * 18.0f - _pickup_scroll;
        if (y < base_y - 6.0f) {
            l->queue_free();
            _pickup_labels.pop_back();
        } else {
            break;
        }
    }
    _layout_pickup_notify();
}

// ============================================================
// 技能栏刷新（轮询 Player->SkillSystem；冷却走 Player._time 时基）
// ============================================================

// ============================================================
// 渲染比例自适应布局（16:9 基准 480×270；其他比例单边延伸视野，
// 右/中/底锚定元素跟随 content_scale_size 重排——渲染分辨率与窗口解耦）
// ============================================================

void GameHUD::_sync_viewport() {
    Vector2i cs;
    if (get_tree() && get_tree()->get_root()) cs = get_tree()->get_root()->get_content_scale_size();
    float vw = cs.x > 0 ? float(cs.x) : 480.0f;
    float vh = cs.y > 0 ? float(cs.y) : 270.0f;
    if (vw == _vw && vh == _vh)
        return;
    _vw = vw;
    _vh = vh;
    _relayout_hud();
}

void GameHUD::_relayout_hud() {
    _layout_right_side();
    _layout_left_column();
    _layout_consumable_bar();
    _layout_skill_bar();
    // 全宽居中标签/全屏遮罩
    if (_continent_label) {
        // 屏幕垂直中间（大横幅居中使用）
        _continent_label->set_position(Vector2(0, _vh * 0.5f - 30.0f));
        _continent_label->set_size(Vector2(_vw, 60));
    }
    if (_interact_label) {
        _interact_label->set_position(Vector2(0, _vh - 40.0f));
        _interact_label->set_size(Vector2(_vw, 30));
    }
    if (_death_overlay) _death_overlay->set_size(Vector2(_vw, _vh));
    if (_ledger_overlay) _ledger_overlay->set_position(Vector2((_vw - 240.0f) * 0.5f, 58));
    if (_combo_label) _combo_label->set_position(Vector2(_vw - 100.0f, 130));
    _layout_pickup_notify();
    _relayout_boss_bars();
}

// 威压/灵压指示器：放在技能栏右侧（节约右上角空间）
void GameHUD::_layout_right_side() {
    // 技能栏行位置（居中技能栏右端 + 8px）
    const float SLOT_W = 20.0f, SLOT_GAP = 2.0f;
    const int COLS = 6;
    const float row_w = COLS * SLOT_W + (COLS - 1) * SLOT_GAP; // 130
    const float x0 = (_vw - row_w) * 0.5f;
    const float y_top = _vh - 48.0f;
    const float y_bot = _vh - 24.0f;
    // 威压放上行右端，灵压放下行右端
    if (_wei_bg) {
        _wei_bg->set_position(Vector2(x0 + row_w + 8.0f, y_top));
        _wei_label->set_position(Vector2(x0 + row_w + 10.0f, y_top - 1));
    }
    if (_lin_bg) {
        _lin_bg->set_position(Vector2(x0 + row_w + 8.0f, y_bot));
        _lin_label->set_position(Vector2(x0 + row_w + 10.0f, y_bot - 1));
    }
}

// 左下角：经验圆（最上）+ 数值条竖排，贴左下角从下往上堆叠。
// 无文字，仅纯色条。法则条化神解锁才显示。
void GameHUD::_layout_left_column() {
    const float bx = BAR_X; // 贴左
    const float RING_S = 32.0f;
    // 从下往上计算：先算境界在最下，再往上堆到生命，最后经验圆在最上
    float y = _vh - 4.0f - BAR_HEIGHT; // 境界行（最下）
    // 境界（最下）
    if (_realm_label) _realm_label->set_position(Vector2(bx, y));
    if (_jiyuan_label) _jiyuan_label->set_position(Vector2(bx + BAR_WIDTH + 8.0f, y + 4.0f));
    y -= ROW_STEP;
    // 饱食
    if (_fullness_bg) {
        _fullness_bg->set_position(Vector2(bx, y));
        _fullness_fill->set_position(Vector2(bx, y));
    }
    y -= ROW_STEP;
    // buff
    if (_buff_icon_row) _buff_icon_row->set_position(Vector2(bx, y - 1.0f));
    if (_buff_label) {
        Vector2 lp = _buff_label->get_position();
        _buff_label->set_position(Vector2(lp.x, y + 4.0f));
    }
    y -= ROW_STEP;
    // 法则（化神解锁才显示）
    if (_law_shown && _law_bg) {
        _law_bg->set_position(Vector2(bx, y));
        _law_fill->set_position(Vector2(bx, y));
        y -= ROW_STEP;
    }
    // 灵力
    if (_energy_bg) {
        _energy_bg->set_position(Vector2(bx, y));
        _energy_fill->set_position(Vector2(bx, y));
    }
    y -= ROW_STEP;
    // 生命
    if (_health_bg) {
        _health_bg->set_position(Vector2(bx, y));
        _health_fill->set_position(Vector2(bx, y));
    }
    // 经验圆
    y -= RING_S + 4.0f;
    if (_xp_bg) {
        Polygon2D *bg_poly = Object::cast_to<Polygon2D>(_xp_bg);
        Polygon2D *fill_poly2 = Object::cast_to<Polygon2D>(_xp_fill);
        if (bg_poly) bg_poly->set_position(Vector2(bx, y));
        if (fill_poly2) fill_poly2->set_position(Vector2(bx, y));
        _xp_label->set_position(Vector2(bx + 2, y + 8.0f));
    }
}

// 左下角：消耗品栏（数字快捷栏 1~6，放在状态栏上方）
void GameHUD::_layout_consumable_bar() {
    const int base = 12 * 4 + 1;
    if (_bar_name_labels.empty() || (int)_skill_bar_nodes.size() < base + 6 * 4)
        return;
    const float SLOT_W = 20.0f, SLOT_GAP = 2.0f;
    const float x0 = BAR_X;
    // 状态栏顶部（生命行 y），消耗品栏在其上方 6px
    int rows = 7;
    if (!_law_shown) rows = 6;
    float health_y = _vh - 4.0f - BAR_HEIGHT - (float)rows * ROW_STEP;
    const float y = health_y - 6.0f - SLOT_W;
    for (int i = 0; i < 6; i++) {
        float x = x0 + i * (SLOT_W + SLOT_GAP);
        int b = base + i * 4;
        if (Control *slot = Object::cast_to<Control>(_skill_bar_nodes[b + 0]))
            slot->set_position(Vector2(x, y));
        if (Control *key = Object::cast_to<Control>(_skill_bar_nodes[b + 1]))
            key->set_position(Vector2(x + 1, y + 1));
        _bar_name_labels[i]->set_position(Vector2(x + 6, y + 4));
        _bar_count_labels[i]->set_position(Vector2(x + 12, y + 12));
    }
}
void GameHUD::_layout_skill_bar() {
    if (_skill_bar_nodes.size() < 12 * 4)
        return;
    const float SLOT_W = 20.0f, SLOT_GAP = 0.0f;
    const int COLS = 6;
    const float row_w = COLS * SLOT_W + (COLS - 1) * SLOT_GAP; // 120 无间隙
    const float x0 = (_vw - row_w) * 0.5f;
    const float y_top = _vh - 48.0f;
    const float y_bot = _vh - 24.0f;
    for (int i = 0; i < 12; i++) {
        int row = i / COLS, col = i % COLS;
        float x = x0 + col * (SLOT_W + SLOT_GAP);
        float y = (row == 0) ? y_top : y_bot;
        if (Control *slot = Object::cast_to<Control>(_skill_bar_nodes[i * 4 + 0]))
            slot->set_position(Vector2(x, y));
        if (Control *key = Object::cast_to<Control>(_skill_bar_nodes[i * 4 + 1]))
            key->set_position(Vector2(x + 1, y + 1));
        _skill_name_labels[i]->set_position(Vector2(x + 6, y + 7));
        _skill_cd_labels[i]->set_position(Vector2(x + 10, y + 12));
    }
    if (_page_badge)
        _page_badge->set_position(Vector2(x0 + row_w + 8.0f, y_bot + 6.0f));
}

void GameHUD::_process(double p_delta) {
    _sync_viewport(); // 渲染比例变更时重排锚定元素
    if (Engine::get_singleton()->is_editor_hint())
        return;
    _update_skill_bar();
    _update_consumable_bar();
    _update_law_bar();
	_update_pressure_indicators();
    _update_buff_label(p_delta);

    // 拾取提示：多条目滚动显示
    _update_pickup(p_delta);

    // 洲名横幅：2.8s 展示，末 0.8s 淡出
    if (_continent_banner_t > 0.0f && _continent_label) {
        _continent_banner_t -= (float)p_delta;
        if (_continent_banner_t <= 0.0f) {
            _continent_banner_t = 0.0f;
            _continent_label->set_visible(false);
        } else if (_continent_banner_t < 0.8f) {
            Color c = _continent_label->get_theme_color("font_color");
            c.a = _continent_banner_t / 0.8f;
            _continent_label->add_theme_color_override("font_color", c);
        }
    }
}

void GameHUD::on_continent_changed(const String &p_id, const String &p_name) {
    if (!_continent_label) return;
    _continent_label->set_text(LOC("—— ") + LOC(p_name) + LOC(" ——"));
    Color c = _continent_label->get_theme_color("font_color");
    c.a = 1.0f;
    _continent_label->add_theme_color_override("font_color", c);
    _continent_label->set_visible(true);
    _continent_banner_t = 2.8f;
}

void GameHUD::on_dongtian_entered() {
    if (!_continent_label) return;
    _continent_label->set_text(LOC("—— 洞天 · 灵地一隅 ——"));
    Color c = _continent_label->get_theme_color("font_color");
    c.a = 1.0f;
    _continent_label->add_theme_color_override("font_color", c);
    _continent_label->set_visible(true);
    _continent_banner_t = 2.8f;
}

void GameHUD::on_dongtian_exited() {
    // 回到外界：重播当前洲横幅（惰性查找，同 GameMenu 的 ContinentManager 模式）
    Node *root = get_tree()->get_current_scene();
    ContinentManager *cm = root ? Object::cast_to<ContinentManager>(
            root->find_child("ContinentManager", false, false)) : nullptr;
    if (cm && !cm->get_current_id().is_empty()) {
        on_continent_changed(cm->get_current_id(), cm->get_current_name());
    }
}

void GameHUD::_on_language_changed(const String &p_locale) {
    // Refresh static labels that are set once in _create_* methods
    if (_realm_label) _realm_label->set_text(LOC("凡人"));
    if (_jiyuan_label) _jiyuan_label->set_text(LOC("机缘已至 [L]"));
    if (_page_badge) _page_badge->set_text(LOC("法宝页 [B 返回]"));
    // 灵力/修为条前缀随境界（凡尘=灵力/修为，仙级=仙元）重取本地化
    bool immortal = false;
    if (!_player && get_tree()) {
        _player = Object::cast_to<Player>(get_tree()->get_root()->find_child("Player", true, false));
    }
    if (_player && _player->get_cultivation()) {
        immortal = _player->get_cultivation()->get_realm_index() >= CultivationSystem::TRUE_IMMORTAL;
    }
    _mana_prefix = immortal ? LOC("仙元") : LOC("灵力");
    _xp_prefix = immortal ? LOC("仙元") : LOC("修为");
    _realm_name = LOC("凡人");
    _refresh_mana_label();
    _refresh_xp_label();
    _refresh_realm_label();
    _update_buff_label(0.0f);
}

void GameHUD::on_buffs_changed(const Array &p_active) {
    _buffs = p_active.duplicate(true);
    _buff_refresh = 0.0f; // 立即重绘
    if (_buffs.is_empty()) {
        if (_buff_label) _buff_label->set_visible(false);
        if (_buff_icon_row) _buff_icon_row->set_visible(false);
    }
}

void GameHUD::_update_buff_label(double p_delta) {
    if (!_buff_label) return;
    if (_buffs.is_empty()) {
        if (_buff_icon_row) _buff_icon_row->set_visible(false);
        return;
    }

    // 本地倒计时（apply/到期时 buffs_changed 会重新同步，漂移可接受）
    for (int i = (int)_buffs.size() - 1; i >= 0; i--) {
        Dictionary d = _buffs[i];
        float rem = float(d["remaining"]) - (float)p_delta;
        if (rem <= 0.0f) {
            _buffs.remove_at(i); // 本地先消失；服务端到期信号随后清场
        } else {
            d["remaining"] = rem;
            _buffs[i] = d;
        }
    }
    if (_buffs.is_empty()) {
        _buff_label->set_visible(false);
        if (_buff_icon_row) _buff_icon_row->set_visible(false);
        return;
    }

    _buff_refresh -= (float)p_delta;
    if (_buff_refresh > 0.0f) return;
    _buff_refresh = 0.5f; // 0.5s 重绘一次足够

    // Buff 图标横排（复用 TextureRect 池，避免每 0.5s 反复分配/释放）
    int shown_icons = 0;
    if (_buff_icon_row) {
        ResourceLoader *loader = ResourceLoader::get_singleton();
        for (int i = 0; i < _buffs.size(); i++) {
            Dictionary d = _buffs[i];
            String id = d.get("id", String());
            if (id.is_empty()) continue;
            String path = "res://assets/textures/buffs/" + id + ".png";
            if (!loader || !loader->exists(path)) continue;
            Ref<Texture2D> tex = loader->load(path);
            if (!tex.is_valid()) continue;
            if (shown_icons >= (int)_buff_icons.size()) {
                TextureRect *tr = memnew(TextureRect);
                tr->set_expand_mode(TextureRect::EXPAND_IGNORE_SIZE);
                tr->set_stretch_mode(TextureRect::STRETCH_KEEP_ASPECT_CENTERED);
                tr->set_mouse_filter(Control::MOUSE_FILTER_IGNORE);
                tr->set_size(Vector2(14.0f, 14.0f));
                _buff_icon_row->add_child(tr);
                _buff_icons.push_back(tr);
            }
            TextureRect *tr = _buff_icons[shown_icons];
            tr->set_texture(tex);
            tr->set_position(Vector2(shown_icons * 16.0f, 0.0f));
            tr->set_visible(true);
            shown_icons++;
        }
        for (int i = shown_icons; i < (int)_buff_icons.size(); i++) {
            if (_buff_icons[i]) _buff_icons[i]->set_visible(false);
        }
        _buff_icon_row->set_visible(_hud_visible && shown_icons > 0);
    }

    String text;
    for (int i = 0; i < _buffs.size(); i++) {
        Dictionary d = _buffs[i];
        if (i > 0) text += "  ";
        text += LOC(String(d["name"])) + " " + String::num_int64((int64_t)Math::ceil(float(d["remaining"]))) + "s";
    }
    float label_x = BAR_X + (shown_icons > 0 ? shown_icons * 16.0f + 2.0f : 0.0f);
    Vector2 lp = _buff_label->get_position();
    _buff_label->set_position(Vector2(label_x, lp.y));
    _buff_label->set_text(text);
    _buff_label->set_visible(_hud_visible);
}

// ============================================================
// 法则之力条（右上角；化神解锁后显示）
// ============================================================

void GameHUD::_create_law_bar() {
    // 法则之力：化神解锁后显示在左列（生命/灵力之下，与修为/饱食同列动态堆叠）
    _build_bar(this, LAW_BAR_Y, Color(0.55f, 0.35f, 0.9f, 1.0f),
               _law_bg, _law_fill, _law_label, LOC("法则 0/100"));
    _law_bg->set_name("LawBg");
    _law_fill->set_name("LawFill");
    _law_label->set_name("LawLabel");
    _law_fill->set_size(Vector2(0, BAR_HEIGHT));
    _law_bg->set_visible(false);
    _law_fill->set_visible(false);
    _law_label->set_visible(false);
}

void GameHUD::_update_law_bar() {
    if (!_law_bg)
        return;
    if (!_player)
        return; // 技能栏轮询先行缓存 _player
    CultivationSystem *cult = _player->get_cultivation();
    if (!cult)
        return;
    double max_law = cult->get_law_power_max();
    bool show = max_law > 0.0 && _hud_visible;
    if (show != _law_shown) {
        _law_shown = show;
        _law_bg->set_visible(show);
        _law_fill->set_visible(show);
        _law_label->set_visible(false); // 纯色条，无文字
        _layout_left_column(); // 显隐切换 → 左列重排补位
        _layout_consumable_bar();
        _layout_skill_bar();
    }
    if (!show)
        return;
    double cur = cult->get_law_power();
    _law_fill->set_size(Vector2(BAR_WIDTH * float(cur / max_law), BAR_HEIGHT));
    _law_label->set_text(LOC("法则 ") + String::num_int64(int64_t(cur)) + LOC("/") + String::num_int64(int64_t(max_law)));
}

// 数字键消耗品栏（技能栏上方一行：1~6 槽，名首字+数量；design/alchemy.md S6）

// ============================================================
// 威压/灵压冷却指示器（技能栏右侧；就绪亮色 / 冷却灰+秒）
// ============================================================

void GameHUD::_create_pressure_indicators() {
	const float x0 = 0.0f; // 由 _layout_right_side() 锚定
	const float y = 0.0f;
	const float W = 66.0f, H = 14.0f;

	// V 威压
	_wei_bg = memnew(ColorRect);
	_wei_bg->set_position(Vector2(x0, y));
	_wei_bg->set_size(Vector2(W, H));
	_wei_bg->set_color(Color(0.12f, 0.10f, 0.05f, 0.85f));
	add_child(_wei_bg);

	_wei_label = memnew(Label);
	_wei_label->set_text(LOC("U 威压"));
	_wei_label->add_theme_font_size_override("font_size", FONT_SIZE_XS);
	_wei_label->add_theme_color_override("font_color", Color(0.9f, 0.7f, 0.3f, 0.95f));
	_wei_label->set_position(Vector2(x0 + 2, y - 1));
	add_child(_wei_label);

	// I 灵压
	_lin_bg = memnew(ColorRect);
	_lin_bg->set_position(Vector2(x0 + W + 4, y));
	_lin_bg->set_size(Vector2(W, H));
	_lin_bg->set_color(Color(0.10f, 0.06f, 0.14f, 0.85f));
	add_child(_lin_bg);

	_lin_label = memnew(Label);
	_lin_label->set_text(LOC("I 灵压"));
	_lin_label->add_theme_font_size_override("font_size", FONT_SIZE_XS);
	_lin_label->add_theme_color_override("font_color", Color(0.7f, 0.5f, 0.95f, 0.95f));
	_lin_label->set_position(Vector2(x0 + W + 6, y - 1));
	add_child(_lin_label);
	_layout_right_side();
}

void GameHUD::_update_pressure_indicators() {
	if (!_wei_bg || !_lin_bg) return;
	if (!_player) return;

	bool show = _hud_visible;
	_wei_bg->set_visible(show);
	_wei_label->set_visible(show);
	_lin_bg->set_visible(show);
	_lin_label->set_visible(show);
	if (!show) return;

	double wei_cd = _player->get_wei_cooldown_left();
	double lin_cd = _player->get_lin_cooldown_left();

	if (wei_cd > 0.05) {
		_wei_label->set_text(vformat(LOC("U %.1fs"), wei_cd));
		_wei_label->add_theme_color_override("font_color", Color(0.4f, 0.35f, 0.30f, 0.9f));
		_wei_bg->set_color(Color(0.08f, 0.06f, 0.03f, 0.7f));
	} else {
		_wei_label->set_text(LOC("U 威压"));
		_wei_label->add_theme_color_override("font_color", Color(1.0f, 0.85f, 0.35f, 0.95f));
		_wei_bg->set_color(Color(0.18f, 0.14f, 0.05f, 0.85f));
	}

	if (lin_cd > 0.05) {
		_lin_label->set_text(vformat(LOC("I %.1fs"), lin_cd));
		_lin_label->add_theme_color_override("font_color", Color(0.40f, 0.30f, 0.35f, 0.9f));
		_lin_bg->set_color(Color(0.06f, 0.03f, 0.10f, 0.7f));
	} else {
		_lin_label->set_text(LOC("I 灵压"));
		_lin_label->add_theme_color_override("font_color", Color(0.85f, 0.65f, 1.0f, 0.95f));
		_lin_bg->set_color(Color(0.12f, 0.07f, 0.18f, 0.85f));
	}
}

void GameHUD::_create_consumable_bar() {
    const float SLOT_W = 20.0f; // 槽尺寸（位置由 _layout_consumable_bar() 统一锚定，底边自适应）
    const int N = 6;
    const float y = 0.0f;

    for (int i = 0; i < N; i++) {
        float x = 0.0f;

        ColorRect *slot = memnew(ColorRect);
        slot->set_position(Vector2(x, y));
        slot->set_size(Vector2(SLOT_W, SLOT_W));
        slot->set_color(Color(0.25f, 0.35f, 0.25f, 0.85f));
        add_child(slot);
        _skill_bar_nodes.push_back(slot);

        Label *key = memnew(Label);
        key->set_text(String::num_int64(i + 1)); // ASCII 数字无需 TXT
        key->add_theme_font_size_override("font_size", 8);
        key->add_theme_color_override("font_color", Color(0.75f, 0.75f, 0.75f, 0.9f));
        key->set_position(Vector2(x + 1, y + 1));
        add_child(key);
        _skill_bar_nodes.push_back(key);

        Label *name = memnew(Label);
        name->set_text(LOC("·"));
        name->add_theme_font_size_override("font_size", 10);
        name->add_theme_color_override("font_color", Color(1, 1, 1, 0.95f));
        name->set_position(Vector2(x + 6, y + 4));
        add_child(name);
        _skill_bar_nodes.push_back(name);
        _bar_name_labels.push_back(name);

        Label *count = memnew(Label);
        count->set_text("");
        count->add_theme_font_size_override("font_size", 8);
        count->add_theme_color_override("font_color", Color(1.0f, 0.95f, 0.6f, 0.95f));
        count->set_position(Vector2(x + 12, y + 12));
        add_child(count);
        _skill_bar_nodes.push_back(count);
        _bar_count_labels.push_back(count);
    }
    _layout_consumable_bar();
}

void GameHUD::_update_consumable_bar() {
    if (_bar_name_labels.empty())
        return;
    if (!_player)
        return; // _update_skill_bar 先行缓存
    Inventory *inv = _player->get_inventory();
    ItemDatabase *db = ItemDatabase::get_singleton();
    for (int i = 0; i < (int)_bar_name_labels.size(); i++) {
        StringName id = _player->get_consumable_bar_slot(i);
        if (id == StringName()) {
            _bar_name_labels[i]->set_text(LOC("·"));
            _bar_name_labels[i]->add_theme_color_override("font_color", Color(1, 1, 1, 0.35f));
            _bar_count_labels[i]->set_text("");
            continue;
        }
        const Item *def = db ? db->get_item(id) : nullptr;
        String name = def ? LOC(def->name) : String(id);
        _bar_name_labels[i]->set_text(name.substr(0, 1));
        int qty = inv ? inv->get_item_count(id) : 0;
        _bar_count_labels[i]->set_text(qty > 0 ? String::num_int64(qty) : "");
        // 耗尽暗显
        _bar_name_labels[i]->add_theme_color_override("font_color",
            qty > 0 ? Color(1, 1, 1, 0.95f) : Color(1, 1, 1, 0.35f));
    }
}

void GameHUD::_update_skill_bar() {
    if (_skill_name_labels.empty())
        return;
    if (!_player) {
        Node *n = get_tree() ? get_tree()->get_root()->find_child("Player", true, false) : nullptr;
        _player = Object::cast_to<Player>(n);
        if (!_player)
            return;
    }
    int page = _player->get_skill_page();
    if (_page_badge)
        _page_badge->set_visible(_hud_visible && page == 1);
    // 槽 i 的数据源：法宝页且对应下行 A~H（slot 6..11）→ 法宝槽 0..5；其余 → 技能槽
    SkillSystem *skills = _player->get_skills();
    ArtifactSystem *arts = _player->get_artifacts();
    ResourceLoader *loader = ResourceLoader::get_singleton();
    for (int i = 0; i < (int)_skill_name_labels.size(); i++) {
        TextureRect *icon = (i < (int)_skill_icon_rects.size()) ? _skill_icon_rects[i] : nullptr;
        auto clear_icon = [&]() {
            if (icon) {
                if (i < (int)_skill_icon_paths.size())
                    _skill_icon_paths[i] = String();
                icon->set_texture(Ref<Texture2D>());
                icon->set_visible(false);
                icon->set_modulate(Color(1.0f, 1.0f, 1.0f, 1.0f));
            }
        };
        bool artifact_side = (page == 1 && i >= 6 && i < 12); // 下行 ASDFGH
        int art_slot = i - 6;
        Dictionary info = artifact_side
            ? (arts ? arts->get_slot_info(art_slot) : Dictionary())
            : (skills ? skills->get_slot_info(i) : Dictionary());
        if (info.is_empty() || info.has("locked")) {
            clear_icon();
            _skill_name_labels[i]->set_text(info.has("locked") ? LOC("×") : LOC("·"));
            _skill_name_labels[i]->add_theme_color_override("font_color", Color(1.0f, 1.0f, 1.0f, 0.95f));
            _skill_name_labels[i]->set_visible(_hud_visible);
            _skill_cd_labels[i]->set_text("");
            continue;
        }
        // 渡劫「只带本命法宝」：次要法宝灰显（×）
        if (info.has("tribulation_off")) {
            clear_icon();
            _skill_name_labels[i]->set_text(LOC("×"));
            _skill_name_labels[i]->add_theme_color_override("font_color", Color(1, 1, 1, 0.35f));
            _skill_name_labels[i]->set_visible(_hud_visible);
            _skill_cd_labels[i]->set_text("");
            continue;
        }
        String entry_id = info.get("id", "");
        String icon_path;
        if (!entry_id.is_empty()) {
            icon_path = artifact_side
                ? ("res://assets/textures/artifacts/artifact_" + entry_id + ".png")
                : ("res://assets/textures/skills/skill_" + entry_id + ".png");
        }
        if (icon && i < (int)_skill_icon_paths.size() && _skill_icon_paths[i] != icon_path) {
            _skill_icon_paths[i] = icon_path;
            Ref<Texture2D> tex;
            if (!icon_path.is_empty() && loader && loader->exists(icon_path))
                tex = loader->load(icon_path);
            icon->set_texture(tex);
        }
        bool has_icon = icon && icon->get_texture().is_valid();
        if (icon)
            icon->set_visible(has_icon);

        String name = info.get("name", "");
        _skill_name_labels[i]->set_text(name.is_empty() ? LOC("·") : name.substr(0, 1));
        _skill_name_labels[i]->set_visible(_hud_visible && !has_icon);

        double rem = double(info.get("cd_remaining", 0.0));
        if (icon && has_icon) {
            icon->set_modulate(rem > 0.0
                ? Color(0.45f, 0.45f, 0.45f, 0.85f)
                : Color(1.0f, 1.0f, 1.0f, 1.0f));
        }
        Color ready_c = artifact_side ? Color(1.0f, 0.85f, 0.4f, 0.95f) : Color(1, 1, 1, 0.95f);
        if (rem > 0.05) {
            _skill_cd_labels[i]->set_text(String::num(rem, 1));
            _skill_name_labels[i]->add_theme_color_override("font_color",
                has_icon ? Color(1, 1, 1, 0.0f) : Color(1, 1, 1, 0.4f));
        } else {
            _skill_cd_labels[i]->set_text("");
            _skill_name_labels[i]->add_theme_color_override("font_color",
                has_icon ? Color(1, 1, 1, 0.0f) : ready_c);
        }
    }
}

// ============================================================
// Boss 血条（顶部居中；SignalBus 驱动）
// ============================================================

GameHUD::BossBarUi *GameHUD::_create_boss_bar_item() {
    // bg/fill/名字直接挂 CanvasLayer；名字用 font 精确度量绝对定位居中（见 on_boss_fight_update）
    const float W = 240.0f, H = 11.0f;
    const float x = (_vw - W) * 0.5f;

    _boss_bars.push_back(BossBarUi());
    BossBarUi &bar = _boss_bars.back();

    bar.bg = memnew(ColorRect);
    bar.bg->set_position(Vector2(x, 8.0f));
    bar.bg->set_size(Vector2(W, H));
    bar.bg->set_color(Color(0.10f, 0.06f, 0.06f, 0.88f));
    bar.bg->set_visible(false);
    add_child(bar.bg);

    bar.fill = memnew(ColorRect);
    bar.fill->set_position(Vector2(x, 8.0f));
    bar.fill->set_size(Vector2(W, H));
    bar.fill->set_color(Color(0.80f, 0.12f, 0.12f, 1.0f));
    bar.fill->set_visible(false);
    add_child(bar.fill);

    bar.name_label = memnew(Label);
    bar.name_label->set_text("");
    bar.name_label->add_theme_font_size_override("font_size", 9);
    bar.name_label->add_theme_color_override("font_color", Color(1.0f, 0.95f, 0.9f, 0.98f));
    bar.name_label->add_theme_color_override("font_outline_color", Color(0, 0, 0, 0.85f));
    bar.name_label->add_theme_constant_override("outline_size", 2);
    bar.name_label->set_visible(false);
    add_child(bar.name_label);

    bar.portrait = memnew(TextureRect);
    bar.portrait->set_name("BossPortrait");
    bar.portrait->set_position(Vector2(x - 24.0f, 8.0f + (H - 20.0f) * 0.5f));
    bar.portrait->set_size(Vector2(20.0f, 20.0f));
    bar.portrait->set_expand_mode(TextureRect::EXPAND_IGNORE_SIZE);
    bar.portrait->set_stretch_mode(TextureRect::STRETCH_KEEP_ASPECT_CENTERED);
    bar.portrait->set_mouse_filter(Control::MOUSE_FILTER_IGNORE);
    bar.portrait->set_visible(false);
    add_child(bar.portrait);

    return &_boss_bars.back();
}

GameHUD::BossBarUi *GameHUD::_find_boss_bar(const String &p_name) {
    for (BossBarUi &b : _boss_bars) {
        if (b.name == p_name) return &b;
    }
    return nullptr;
}

void GameHUD::_relayout_boss_bars() {
    // 任意数量：自上而下排列；若任一条带头像则拉大行距避免 20×20 头像重叠
    const float W = 240.0f, H = 11.0f;
    const float x = (_vw - W) * 0.5f;
    bool has_any_portrait = false;
    for (const BossBarUi &b : _boss_bars) {
        if (b.portrait && b.portrait->get_texture().is_valid()) {
            has_any_portrait = true;
            break;
        }
    }
    const float step = has_any_portrait ? 22.0f : 14.0f;
    for (int i = 0; i < (int)_boss_bars.size(); i++) {
        BossBarUi &b = _boss_bars[i];
        float y = 8.0f + (float)i * step;
        if (b.bg) b.bg->set_position(Vector2(x, y));
        if (b.fill) b.fill->set_position(Vector2(x, y));
        if (b.name_label) _position_boss_name(&b, x, y);
        if (b.portrait) b.portrait->set_position(Vector2(x - 24.0f, y + (H - 20.0f) * 0.5f));
    }
}

// 名字用 font 实际度量（宽度=get_string_size.x，高度=get_height）绝对定位居中于血条，
// 再上移 2px 补偿 CJK 字形在 line-height 内的视觉偏下
void GameHUD::_position_boss_name(BossBarUi *p_bar, float p_x, float p_y) {
    const float W = 240.0f, H = 11.0f;
    Label *lbl = p_bar->name_label;
    Ref<Font> font = lbl->get_theme_font("font");
    int fs = lbl->get_theme_font_size("font_size");
    Size2 t = font.is_valid()
            ? font->get_string_size(lbl->get_text(), HORIZONTAL_ALIGNMENT_LEFT, -1, fs)
            : lbl->get_minimum_size();
    float tw = Math::min((float)t.x, W);
    float th = font.is_valid() ? (float)font->get_height(fs) : Math::min((float)t.y, H);
    lbl->set_position(Vector2(p_x + (W - tw) * 0.5f, p_y + (H - th) * 0.5f - 1.0f));
    lbl->set_size(Vector2(tw, th));
}

void GameHUD::on_boss_fight_update(const String &p_name, double p_current, double p_max) {
    if (p_max <= 0.0)
        return;
    BossBarUi *bar = _find_boss_bar(p_name);
    if (!bar) {
        bar = _create_boss_bar_item();
        bar->name = p_name;
        bar->realm_tag = _boss_realm_tag(p_name); // 建条时解析一次缓存（Boss realm 战内不变）
        // 建条时加载 Boss 头像（按 enemy_id 查找 boss_icons/boss_<id>.png，缺失则留空隐藏）
        if (bar->portrait) {
            String eid = _boss_enemy_id(p_name);
            if (!eid.is_empty()) {
                String path = "res://assets/textures/boss_icons/boss_" + eid + ".png";
                ResourceLoader *loader = ResourceLoader::get_singleton();
                if (loader && loader->exists(path)) {
                    Ref<Texture2D> tex = loader->load(path);
                    if (tex.is_valid())
                        bar->portrait->set_texture(tex);
                }
            }
        }
        _relayout_boss_bars();
    }
    float frac = Math::clamp(float(p_current / p_max), 0.0f, 1.0f);
    bar->fill->set_size(Vector2(240.0f * frac, 11.0f));
    // 名字后附修为境界名（压迫感）：「幽谷螭龙 · 大乘」；无 realm 标注的老怪只显名字
    String disp = LOC(p_name);
    if (!bar->realm_tag.is_empty())
        disp += TXT(" · ") + bar->realm_tag;
    bar->name_label->set_text(disp);
    bar->alive = p_current > 0.0;
    bool show = _hud_visible && bar->alive;
    bar->bg->set_visible(show);
    bar->fill->set_visible(show);
    bar->name_label->set_visible(show);
    if (bar->portrait)
        bar->portrait->set_visible(show && bar->portrait->get_texture().is_valid());
    _relayout_boss_bars(); // 名字按最新文本宽度重定位居中
}

String GameHUD::_boss_realm_tag(const String &p_name) const {
    SceneTree *st = get_tree();
    if (!st)
        return String();
    TypedArray<Node> enemies = st->get_nodes_in_group("enemies");
    for (int i = 0; i < enemies.size(); i++) {
        Enemy *e = Object::cast_to<Enemy>(enemies[i]);
        if (!e)
            continue;
        String nm = e->get_display_name().is_empty() ? String(e->get_name()) : e->get_display_name();
        if (nm == p_name && e->get_realm() > 0) { // realm 0 = 未标注，不显「凡人」
            return CultivationSystem::realm_name_of(e->get_realm());
        }
    }
    return String();
}

String GameHUD::_boss_enemy_id(const String &p_name) const {
    SceneTree *st = get_tree();
    if (!st)
        return String();
    TypedArray<Node> enemies = st->get_nodes_in_group("enemies");
    for (int i = 0; i < enemies.size(); i++) {
        Enemy *e = Object::cast_to<Enemy>(enemies[i]);
        if (!e)
            continue;
        String nm = e->get_display_name().is_empty() ? String(e->get_name()) : e->get_display_name();
        if (nm == p_name && !e->get_enemy_id().is_empty())
            return e->get_enemy_id();
    }
    return String();
}

void GameHUD::on_boss_fight_ended(const String &p_name) {
    for (auto it = _boss_bars.begin(); it != _boss_bars.end(); ++it) {
        if (it->name == p_name) {
            if (it->bg) it->bg->queue_free();
            if (it->fill) it->fill->queue_free();
            if (it->name_label) it->name_label->queue_free();
            if (it->portrait) it->portrait->queue_free();
            _boss_bars.erase(it);
            _relayout_boss_bars();
            return;
        }
    }
}

// ============================================================
// Input
// ============================================================

void GameHUD::_unhandled_input(const Ref<InputEvent> &p_event) {
    if (Engine::get_singleton()->is_editor_hint())
        return;

    Ref<InputEventKey> key = p_event;
    if (key.is_null() || !key->is_pressed() || key->is_echo())
        return;

    if (key->get_keycode() == KEY_F4) { // Toggle gameplay HUD
        set_hud_visible(!_hud_visible);
    }
}

// ============================================================
// Visibility switches
// ============================================================

void GameHUD::_apply_hud_visibility() {
    if (_health_bg)     _health_bg->set_visible(_hud_visible);
    if (_health_fill)   _health_fill->set_visible(_hud_visible);
    if (_health_label)  _health_label->set_visible(false);
    if (_energy_bg)     _energy_bg->set_visible(_hud_visible);
    if (_energy_fill)   _energy_fill->set_visible(_hud_visible);
    if (_energy_label)  _energy_label->set_visible(false);
    if (_xp_bg)         Object::cast_to<CanvasItem>(_xp_bg)->set_visible(_hud_visible);
    if (_xp_fill)       Object::cast_to<CanvasItem>(_xp_fill)->set_visible(_hud_visible);
    if (_xp_label)      _xp_label->set_visible(false);
    if (_realm_label)   _realm_label->set_visible(_hud_visible);
    if (_jiyuan_label)  _jiyuan_label->set_visible(_hud_visible && _xp_progress >= 1.0f);
    // 饱食度条：辟谷后隐藏
    bool show_fullness = _hud_visible && !_bigu;
    if (_fullness_bg) _fullness_bg->set_visible(show_fullness);
    if (_fullness_fill) _fullness_fill->set_visible(show_fullness);
    if (_fullness_label) _fullness_label->set_visible(false);
    // Combo/prompt manage their own visibility; only show when HUD is on
    if (_combo_label)   _combo_label->set_visible(_hud_visible && _combo_count >= 3);
    if (_interact_label) _interact_label->set_visible(_hud_visible && _prompt_showing);
    for (CanvasItem *n : _skill_bar_nodes) {
        if (n) n->set_visible(_hud_visible);
    }
    for (int i = 0; i < (int)_skill_name_labels.size(); i++) {
        bool has_icon = i < (int)_skill_icon_rects.size() && _skill_icon_rects[i] &&
                _skill_icon_rects[i]->get_texture().is_valid();
        if (_skill_name_labels[i])
            _skill_name_labels[i]->set_visible(_hud_visible && !has_icon);
    }
    if (_page_badge) {
        int page = _player ? _player->get_skill_page() : 0;
        _page_badge->set_visible(_hud_visible && page == 1);
    }
    // 拾取提示：随 HUD 显隐（F4 隐藏时一并隐藏，避免残留孤立标签）
    for (Label *l : _pickup_labels) {
        if (l) l->set_visible(_hud_visible);
    }
    // Buff 行与图标行：随 HUD 显隐且仅在有 buff 时可见
    bool has_buffs = !_buffs.is_empty();
    if (_buff_label) _buff_label->set_visible(_hud_visible && has_buffs);
    if (_buff_icon_row) {
        bool any_icon = false;
        for (TextureRect *tr : _buff_icons) {
            if (tr && tr->is_visible()) {
                any_icon = true;
                break;
            }
        }
        _buff_icon_row->set_visible(_hud_visible && has_buffs && any_icon);
    }
    // 多 Boss 血条：按各自 alive 状态恢复/隐藏
    for (BossBarUi &b : _boss_bars) {
        bool s = _hud_visible && b.alive;
        if (b.bg) b.bg->set_visible(s);
        if (b.fill) b.fill->set_visible(s);
        if (b.name_label) b.name_label->set_visible(s);
        if (b.portrait) b.portrait->set_visible(s && b.portrait->get_texture().is_valid());
    }
}

void GameHUD::set_hud_visible(bool p_visible) {
    _hud_visible = p_visible;
    _apply_hud_visibility();
}


// ============================================================
// Update helpers
// ============================================================

void GameHUD::_update_bar(ColorRect *p_fill, float p_current, float p_max, bool p_horizontal) {
    if (!p_fill || p_max <= 0.0f)
        return;

    float ratio = Math::clamp(p_current / p_max, 0.0f, 1.0f);
    Vector2 size = p_fill->get_size();
    if (p_horizontal) {
        size.x = BAR_WIDTH * ratio;
    } else {
        size.y = BAR_HEIGHT * ratio;
    }
    p_fill->set_size(size);
}

// ============================================================
// Callbacks
// ============================================================

void GameHUD::on_player_health_changed(float p_current, float p_max) {
    _health_current = p_current;
    _health_max = p_max;
    _update_bar(_health_fill, p_current, p_max);

    // Color shifts toward red as health decreases
    float ratio = Math::clamp(p_current / p_max, 0.0f, 1.0f);
    Color c = _health_color.lerp(Color(0.6f, 0.45f, 0.15f, 1), 1.0f - ratio);
    _health_fill->set_color(c);

    if (_health_label) {
        _health_label->set_text(
            LOC("生命 ") + String::num_int64(int(p_current)) + "/" + String::num_int64(int(p_max)));
    }
}

void GameHUD::_refresh_mana_label() {
    if (_energy_label) {
        _energy_label->set_text(
            _mana_prefix + " " + String::num_int64(int64_t(_mana_current)) +
            "/" + String::num_int64(int64_t(_mana_max)));
    }
}

void GameHUD::_refresh_xp_label() {
    if (_xp_label) {
        _xp_label->set_text(
            _xp_prefix + String::num_int64(int64_t(_xp_progress * 100.0f)) + "%");
    }
}

void GameHUD::_refresh_realm_label() {
    if (_realm_label) {
        _realm_label->set_text(_realm_name);
    }
}

void GameHUD::on_spiritual_energy_changed(int64_t p_current, int64_t p_max, float p_progress) {
    // 修为经验圆：水位从底部注入（Polygon2D 圆切片）
    _xp_progress = p_progress;
    if (_xp_fill) {
        Polygon2D *fill = Object::cast_to<Polygon2D>(_xp_fill);
        const float R = 16.0f;
        if (p_progress <= 0.0f) {
            PackedVector2Array empty;
            empty.append(Vector2(R, R));
            fill->set_polygon(empty);
        } else if (p_progress >= 1.0f) {
            PackedVector2Array full;
            for (int i = 0; i < 64; i++) {
                float a = 2.0f * godot::Math::PI * (float)i / 64.0f;
                full.append(Vector2(R + cos(a) * R, R + sin(a) * R));
            }
            fill->set_polygon(full);
        } else {
            // 水位 y = 2R(1-p)，从底部注入
            float h = p_progress * 2.0f * R;
            float water_y = 2.0f * R - h;
            float alpha = Math::abs(1.0f - 2.0f * p_progress);
            if (alpha > 1.0f) alpha = 1.0f;
            float theta = acos(1.0f - 2.0f * p_progress);
            int arc = 32;
            PackedVector2Array verts;
            // 左交点
            float x_l = R - R * sin(theta);
            verts.append(Vector2(x_l, water_y));
            // 底部弧（从 θ 到 2π-θ）
            for (int i = 0; i < arc; i++) {
                float a = theta + (2.0f * godot::Math::PI - 2.0f * theta) * (float)i / (float)(arc - 1);
                verts.append(Vector2(R + R * cos(a), R + R * sin(a)));
            }
            // 右交点
            float x_r = R + R * sin(theta);
            verts.append(Vector2(x_r, water_y));
            fill->set_polygon(verts);
        }
    }
    // 修为圆满 → 提示机缘已至
    bool jiyuan = (p_max > 0) && p_progress >= 1.0f;
    if (_jiyuan_label)
        _jiyuan_label->set_visible(_hud_visible && jiyuan);
    _refresh_xp_label();
}

void GameHUD::on_mana_changed(double p_current, double p_max) {
    _mana_current = p_current;
    _mana_max = p_max;
    _update_bar(_energy_fill, float(p_current), float(p_max));
    _refresh_mana_label();
}

void GameHUD::on_realm_changed(int p_old_realm, int p_new_realm, const String &p_realm_name) {
    _realm_name = p_realm_name;
    _refresh_realm_label();
    if (_realm_label) {
        _realm_label->add_theme_color_override("font_color", Color(1.0f, 0.85f, 0.3f, 1));
    }

    // 法力体系随境界切换：凡尘用灵力，仙级用仙元
    bool immortal = p_new_realm >= CultivationSystem::TRUE_IMMORTAL;
    String new_prefix = immortal ? LOC("仙元") : LOC("灵力");
    if (new_prefix != _mana_prefix) {
        _mana_prefix = new_prefix;
        _refresh_mana_label();
    }

    // 修为条同步：真仙+ 修为经验即仙元（九九归一），条名改显「仙元」
    String new_xp_prefix = immortal ? LOC("仙元") : LOC("修为");
    if (new_xp_prefix != _xp_prefix) {
        _xp_prefix = new_xp_prefix;
        _refresh_xp_label();
    }
}

void GameHUD::on_fullness_changed(float p_current, float p_max) {
    _fullness_current = p_current;
    _fullness_max = p_max;
    _update_bar(_fullness_fill, p_current, p_max);
    if (_fullness_label) {
        // 归零（饥饿）：标红提示
        _fullness_label->set_text(LOC("饱食 ") + String::num_int64(int64_t(p_current)) + "/" +
                                  String::num_int64(int64_t(p_max)));
        Color c = p_current <= 0.0f ? Color(1.0f, 0.35f, 0.35f, 1) : Color(1, 1, 1, 1);
        _fullness_label->add_theme_color_override("font_color", c);
        _fullness_fill->set_color(p_current <= 0.0f
            ? Color(0.75f, 0.2f, 0.2f, 1.0f) : _fullness_color);
    }
}

void GameHUD::on_bigu_changed(bool p_bigu) {
    _bigu = p_bigu;
    // 辟谷：不需要进食，隐藏饱食度条
    if (_fullness_bg) _fullness_bg->set_visible(_hud_visible && !p_bigu);
    if (_fullness_fill) _fullness_fill->set_visible(_hud_visible && !p_bigu);
    if (_fullness_label) _fullness_label->set_visible(false);
}

void GameHUD::on_ledger_inspect(const Dictionary &p_data, bool p_show) {
    if (!_ledger_overlay || _ledger_lines.size() < 5)
        return;
    _ledger_overlay->set_visible(p_show);
    if (!p_show)
        return;
    String origin = LOC(String(p_data.get("origin", TXT("后天修炼"))));
    String body = LOC(String(p_data.get("original_body", TXT("凡人"))));
    int ledger_life = int(p_data.get("ledger_lifespan", 0));
    int actual_life = int(p_data.get("actual_lifespan", 0));
    bool protected_ = bool(p_data.get("soul_protection", false));
    String realm = LOC(String(p_data.get("realm_name", String())));

    if (bool(p_data.get("trial", false))) {
        // 秦广王审判叙事（初次核簿 → 放还阳/划名提示）
        _ledger_lines[0]->set_text(LOC("—— 一殿 · 秦广王 初审 ——"));
        _ledger_lines[1]->set_text(LOC("簿对：出身 ") + origin + LOC(" · 原身 ") + body);
        _ledger_lines[2]->set_text(LOC("境界 ") + realm + LOC("，簿上寿元 ") + String::num_int64(ledger_life) +
                                   LOC("，实际 ") + _lifespan_txt(actual_life));
        _ledger_lines[3]->set_text(LOC("「阳寿未绝，放还阳去；"));
        _ledger_lines[4]->set_text(LOC("  若改簿划名，永离勾魂。」"));
        for (int i = 0; i < 5; i++)
            _ledger_lines[i]->add_theme_color_override("font_color", Color(0.9f, 0.9f, 0.95f, 1));
        return;
    }

    _ledger_lines[0]->set_text(LOC("—— 生死簿 · 崔判官 ——"));
    _ledger_lines[1]->set_text(LOC("出身：") + origin + LOC("   原身：") + body);
    _ledger_lines[2]->set_text(LOC("境界：") + realm);
    _ledger_lines[3]->set_text(LOC("簿上寿元：") + String::num_int64(ledger_life) +
                               LOC("    实际：") + _lifespan_txt(actual_life));
    _ledger_lines[4]->set_text(protected_ ? LOC("名讳已划——免死一次！") : LOC("注：簿上阳寿已尽，勾魂将至"));
    // 信息差着色：实际无限（跳出五行）金 / 实际 > 簿上 绿 / 其余红
    Color c = actual_life < 0 ? Color(1.0f, 0.85f, 0.4f, 1)
            : actual_life > ledger_life ? Color(0.5f, 0.9f, 0.5f, 1) : Color(1.0f, 0.5f, 0.5f, 1);
    _ledger_lines[3]->add_theme_color_override("font_color", c);
}

void GameHUD::on_combo_changed(int p_count) {
    _combo_count = p_count;
    if (!_combo_label) return;

    if (p_count >= 3) {
        _combo_label->set_visible(_hud_visible);
        _combo_label->set_text(String::num_int64(p_count) + " HIT");

        // Color gets more intense with higher combos
        Color combo_colors[] = {
            Color(1, 1, 1, 1),       // 0-2 (not shown)
            Color(1, 0.9f, 0.5f, 1), // 3-5
            Color(1, 0.7f, 0.2f, 1), // 6-9
            Color(1, 0.4f, 0.1f, 1), // 10+
        };
        int idx = p_count >= 10 ? 3 : (p_count >= 6 ? 2 : 1);
        _combo_label->add_theme_color_override("font_color", combo_colors[idx]);

        // Pulse scale for impact
        float scale = 1.0f + Math::sin(float(p_count) * 0.5f) * 0.1f;
        _combo_label->set_scale(Vector2(scale, scale));
    } else {
        _combo_label->set_visible(false);
    }
}

void GameHUD::on_combo_ended(int p_final_count) {
    if (_combo_label && p_final_count >= 3) {
        _combo_label->set_text(String::num_int64(p_final_count) + " HIT!");
        _combo_label->set_visible(_hud_visible);
        // Will be hidden on next combo change or after a timeout
    }
}

void GameHUD::on_interaction_prompt(const String &p_text, bool p_show) {
    _prompt_showing = p_show;
    if (!_interact_label) return;
    // 渲染期兜底翻译：部分上游（NarrativeNode.prompt 等）传原始中文，
    // 已在源头 LOC 的文本查表不中会原样回落，双重包裹无害
    _interact_label->set_text(LOC(p_text));
    _interact_label->set_visible(_hud_visible && p_show);
}

void GameHUD::on_player_died() {
    // 玩家阵亡即撤下全部 Boss 条（多 Boss 同场）
    for (BossBarUi &b : _boss_bars) {
        if (b.bg) b.bg->queue_free();
        if (b.fill) b.fill->queue_free();
        if (b.name_label) b.name_label->queue_free();
        if (b.portrait) b.portrait->queue_free();
    }
    _boss_bars.clear();
    if (_death_overlay) {
        _death_overlay->set_visible(true);
    }
}

void GameHUD::on_player_respawned() {
    if (_death_overlay) {
        _death_overlay->set_visible(false);
    }
}

} // namespace godot
