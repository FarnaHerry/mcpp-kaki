#ifndef CPP_KAKI_TOWN_TRANSITION_ZONE_H
#define CPP_KAKI_TOWN_TRANSITION_ZONE_H

#include <godot_cpp/classes/area2d.hpp>
#include <godot_cpp/variant/string.hpp>
#include <godot_cpp/variant/vector2.hpp>

namespace godot {

class CollisionShape2D;
class Polygon2D;

// 城镇过渡区（外圈含安全区）：只提供背景过渡与敌人隔离，不提供休整或城镇交互。
// WorldCommon 仅在外圈布置道路/树木/灯柱；房屋、NPC、SafeZone 回复仍限内圈。
class TownTransitionZone : public Area2D {
	GDCLASS(TownTransitionZone, Area2D);

public:
	void _ready() override;
	void _process(double p_delta) override;
	void _on_body_entered(Node2D *p_body);
	void _on_body_exited(Node2D *p_body);

	// add_child 之后调用：外框全尺寸（含内圈）+ 城镇名。
	void setup(const Vector2 &p_size, const String &p_town_name);

	// 世界坐标是否处于任一城镇外框（含安全区，用于刷怪/索敌隔离）。
	static bool is_point_in_transition(const Vector2 &p_point);
	// 点位于外框内时返回最近水平出口方向（-1/+1），否则 0；Enemy 用来自然退出。
	static float get_exit_direction_x(const Vector2 &p_point);

	String get_town_name() const { return _town_name; }

protected:
	static void _bind_methods();

private:
	Vector2 _half = Vector2(240, 90);
	String _town_name;
	CollisionShape2D *_shape = nullptr;
	Polygon2D *_tint = nullptr;
	bool _player_inside = false;
	float _msg_t = 0.0f;

	void _rebuild_tint();
	void _say(const String &p_text, float p_secs);
};

} // namespace godot

#endif // CPP_KAKI_TOWN_TRANSITION_ZONE_H
