#include "town_transition_zone.h"

#include "safe_zone.h"
#include "../utils/text.h"

#include <godot_cpp/classes/collision_shape2d.hpp>
#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/classes/polygon2d.hpp>
#include <godot_cpp/classes/rectangle_shape2d.hpp>
#include <godot_cpp/classes/scene_tree.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/core/math.hpp>

import mcpp_kaki.utils; // SignalBus

namespace godot {

void TownTransitionZone::_bind_methods() {
	ClassDB::bind_method(D_METHOD("setup", "size", "town_name"), &TownTransitionZone::setup);
	ClassDB::bind_method(D_METHOD("get_town_name"), &TownTransitionZone::get_town_name);
	ClassDB::bind_static_method("TownTransitionZone", D_METHOD("is_point_in_transition", "point"), &TownTransitionZone::is_point_in_transition);
	ClassDB::bind_method(D_METHOD("_on_body_entered", "body"), &TownTransitionZone::_on_body_entered);
	ClassDB::bind_method(D_METHOD("_on_body_exited", "body"), &TownTransitionZone::_on_body_exited);
}

void TownTransitionZone::_ready() {
	if (Engine::get_singleton()->is_editor_hint())
		return;

	add_to_group("town_transition_zones");
	set_collision_layer_value(1, false);
	set_collision_mask_value(3, true); // 仅玩家：区域提示，不拦截任何 body
	set_deferred("monitoring", true);
	set_deferred("monitorable", false);

	connect("body_entered", Callable(this, "_on_body_entered"));
	connect("body_exited", Callable(this, "_on_body_exited"));

	_shape = memnew(CollisionShape2D);
	Ref<RectangleShape2D> rect;
	rect.instantiate();
	rect->set_size(_half * 2.0f);
	_shape->set_shape(rect);
	add_child(_shape);

	_rebuild_tint();
	set_process(true);
}

void TownTransitionZone::setup(const Vector2 &p_size, const String &p_town_name) {
	_half = p_size * 0.5f;
	_town_name = p_town_name;
	if (_shape) {
		Ref<RectangleShape2D> rect = _shape->get_shape();
		if (rect.is_valid())
			rect->set_size(p_size);
	}
	_rebuild_tint();
}

void TownTransitionZone::_rebuild_tint() {
	if (!_tint) {
		_tint = memnew(Polygon2D);
		_tint->set_name("TransitionTint");
		_tint->set_z_index(-10);
		add_child(_tint);
	}
	// 冷色外缘 → 暖色内圈的地染底层；不生成任何交互内容。
	_tint->set_color(Color(0.72f, 0.82f, 0.62f, 0.025f));
	PackedVector2Array pts;
	pts.append(Vector2(-_half.x, -_half.y));
	pts.append(Vector2(_half.x, -_half.y));
	pts.append(Vector2(_half.x, _half.y));
	pts.append(Vector2(-_half.x, _half.y));
	_tint->set_polygon(pts);
}

bool TownTransitionZone::is_point_in_transition(const Vector2 &p_point) {
	SceneTree *st = Object::cast_to<SceneTree>(Engine::get_singleton()->get_main_loop());
	if (!st)
		return false;
	TypedArray<Node> zones = st->get_nodes_in_group("town_transition_zones");
	for (int i = 0; i < zones.size(); i++) {
		TownTransitionZone *z = Object::cast_to<TownTransitionZone>(zones[i]);
		if (!z)
			continue;
		Vector2 d = p_point - z->get_global_position();
		if (Math::abs(d.x) <= z->_half.x && Math::abs(d.y) <= z->_half.y)
			return true;
	}
	return false;
}

float TownTransitionZone::get_exit_direction_x(const Vector2 &p_point) {
	SceneTree *st = Object::cast_to<SceneTree>(Engine::get_singleton()->get_main_loop());
	if (!st)
		return 0.0f;
	TypedArray<Node> zones = st->get_nodes_in_group("town_transition_zones");
	for (int i = 0; i < zones.size(); i++) {
		TownTransitionZone *z = Object::cast_to<TownTransitionZone>(zones[i]);
		if (!z)
			continue;
		Vector2 d = p_point - z->get_global_position();
		if (Math::abs(d.x) <= z->_half.x && Math::abs(d.y) <= z->_half.y)
			return d.x < 0.0f ? -1.0f : 1.0f;
	}
	return 0.0f;
}

void TownTransitionZone::_on_body_entered(Node2D *p_body) {
	if (p_body->get_name() != StringName("Player"))
		return;
	if (p_body->get_global_position().distance_to(get_global_position()) > _half.length())
		return; // 重挂载帧的幽灵 enter 守卫
	_player_inside = true;
	if (!SafeZone::is_point_safe(p_body->get_global_position()))
		_say(LOC("已进入城镇过渡带 · 妖兽止步（休整请入内圈）"), 1.8f);
}

void TownTransitionZone::_on_body_exited(Node2D *p_body) {
	if (p_body->get_name() != StringName("Player"))
		return;
	_player_inside = false;
	if (!SafeZone::is_point_safe(p_body->get_global_position()))
		_say(LOC("已离开安全区，妖兽重新窥伺"), 1.5f);
}

void TownTransitionZone::_say(const String &p_text, float p_secs) {
	SignalBus *bus = SignalBus::get_singleton();
	if (bus)
		bus->emit_signal("interaction_prompt", p_text, true);
	_msg_t = p_secs;
}

void TownTransitionZone::_process(double p_delta) {
	if (_msg_t <= 0.0f)
		return;
	_msg_t -= float(p_delta);
	if (_msg_t <= 0.0f) {
		SignalBus *bus = SignalBus::get_singleton();
		if (bus)
			bus->emit_signal("interaction_prompt", "", false);
	}
}

} // namespace godot
