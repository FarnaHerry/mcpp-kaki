extends RefCounted
## GDScript 显示文本入口：与 C++ LOC() 共用 Localization 和 locale_en.json。
## 中文原文即翻译键；中文模式、节点未就绪或缺译文时原样回退。
static func localize(text: String) -> String:
	var tree := Engine.get_main_loop() as SceneTree
	if tree == null or tree.current_scene == null:
		return text
	var localization := tree.current_scene.get_node_or_null("Localization")
	if localization == null:
		return text
	var translated := String(localization.call("translate", text))
	return text if translated.is_empty() else translated
