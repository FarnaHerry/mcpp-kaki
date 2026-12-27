module;

#include <godot_cpp/classes/collision_shape2d.hpp>
#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/classes/gd_script.hpp>
#include <godot_cpp/classes/polygon2d.hpp>
#include <godot_cpp/classes/rectangle_shape2d.hpp>
#include <godot_cpp/classes/resource_loader.hpp>
#include <godot_cpp/core/class_db.hpp>

module mcpp_kaki.combat;

namespace godot {

void Projectile::_bind_methods() {
	ClassDB::bind_method(D_METHOD("set_source", "source"), &Projectile::set_source);
	ClassDB::bind_method(D_METHOD("get_source"), &Projectile::get_source);
	ClassDB::bind_method(D_METHOD("get_damage"), &Projectile::get_damage);
	ClassDB::bind_method(D_METHOD("get_damage_category"), &Projectile::get_damage_category);
	ClassDB::bind_method(D_METHOD("get_element"), &Projectile::get_element);
	ClassDB::bind_method(D_METHOD("set_element", "element"), &Projectile::set_element);
	ClassDB::bind_method(D_METHOD("_on_body_entered", "body"), &Projectile::_on_body_entered);

	ADD_PROPERTY(PropertyInfo(Variant::INT, "element"), "set_element", "get_element");
}

void Projectile::_ready() {
	if (Engine::get_singleton()->is_editor_hint())
		return;

	// Projectile detects bodies on target layer (set by creator, default 3 = Player)
	set_collision_layer_value(1, false); // Not on any body layer itself
	// Collision mask is set by the creator — default to detect Player (layer 3)
	set_collision_mask_value(3, true);
	// monitoring 必须开：body_entered 由本节点主动检测发出
	// （此前 monitoring=false，投射物从未造成过伤害——潜伏 bug）
	set_monitoring(true);
	set_monitorable(true);

	connect("body_entered", Callable(this, "_on_body_entered"));

	// Collision shape (small)
	CollisionShape2D *shape = memnew(CollisionShape2D);
	Ref<RectangleShape2D> rect;
	rect.instantiate();
	rect->set_size(Vector2(12, 8));
	shape->set_shape(rect);
	add_child(shape);

	_create_visual();
}

void Projectile::_create_visual() {
	// Small arrow/diamond shape
	Polygon2D *visual = memnew(Polygon2D);
	visual->set_name("ProjVisual");
	visual->set_color(visual_color);
	PackedVector2Array arrow;
	arrow.append(Vector2(8, 0));   // tip
	arrow.append(Vector2(-4, -4)); // top back
	arrow.append(Vector2(-2, 0));  // notch
	arrow.append(Vector2(-4, 4));  // bottom back
	visual->set_polygon(arrow);
	add_child(visual);

	Ref<GDScript> projectile_visual = ResourceLoader::get_singleton()->load("res://scripts/art/projectile_visual.gd");
	if (projectile_visual.is_valid())
		projectile_visual->call("attach", this);
}

void Projectile::_physics_process(double p_delta) {
	if (Engine::get_singleton()->is_editor_hint())
		return;

	_age += p_delta;
	if (_age >= lifetime) {
		queue_free();
		return;
	}

	// Move in direction
	Vector2 pos = get_position();
	pos += direction * speed * p_delta;
	set_position(pos);

	// Rotate to face direction
	set_rotation(direction.angle());
}

Node *Projectile::get_source() const {
	// 发射者可能在弹体命中前已被释放。
	return _source_id ? Object::cast_to<Node>(ObjectDB::get_instance(_source_id)) : nullptr;
}

void Projectile::_on_body_entered(Node2D *p_body) {
	if (!p_body) return;

	// Don't hit our own source
	Node *source = get_source();
	if (p_body == source) return;

	// 类型化伤害入口优先（DamageCalculator 统一结算），退回旧 take_damage（物理）
	if (p_body->has_method("take_damage_typed")) {
		p_body->call("take_damage_typed", damage, int(damage_category), int(element), source);
	} else if (p_body->has_method("take_damage")) {
		p_body->call("take_damage", damage, source);
	}

	queue_free();
}

} // namespace godot
