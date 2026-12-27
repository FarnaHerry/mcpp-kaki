module;

#include "../utils/text.h"
#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/classes/scene_tree.hpp>
#include <godot_cpp/core/class_db.hpp>

module mcpp_kaki.inventory;
#include <godot_cpp/variant/utility_functions.hpp>

import mcpp_kaki.core;
namespace godot {

ItemDatabase *ItemDatabase::_singleton = nullptr;

ItemDatabase::ItemDatabase() {
	// Singleton set in _ready() after entering scene tree
}

ItemDatabase::~ItemDatabase() {
	if (_singleton == this) {
		_singleton = nullptr;
	}
}

void ItemDatabase::_ready() {
	if (Engine::get_singleton()->is_editor_hint())
		return;

	_singleton = this;

	// Try DataLoader (JSON external data) first; fall back to hardcoded
	Node *scene = get_tree()->get_current_scene();
	DataLoader *dl = scene ? Object::cast_to<DataLoader>(scene->find_child("DataLoader", true, false)) : nullptr;
	if (dl) {
		Array all = dl->get_all_items();
		if (all.size() > 0) {
			for (int i = 0; i < all.size(); i++) {
				Dictionary d = all[i];
				Item it;
				it.id = StringName(d["id"]);
				it.name = String(d["name"]);
				it.description = String(d["desc"]);
				it.type = Item::Type(int(d.get("type", 0)));
				it.max_stack = int(d.get("max_stack", 99));
				it.grade = int(d.get("grade", 0));
				if (d.has("heal_amount")) it.heal_amount = float(d["heal_amount"]);
				if (d.has("heal_pct")) it.heal_pct = float(d["heal_pct"]);
				if (d.has("mana_amount")) it.mana_amount = float(d["mana_amount"]);
				if (d.has("energy_amount")) it.energy_amount = float(d["energy_amount"]);
				if (d.has("fullness_amount")) it.fullness_amount = float(d["fullness_amount"]);
				if (d.has("buy_price")) it.buy_price = int(d["buy_price"]);
				if (d.has("sell_price")) it.sell_price = int(d["sell_price"]);
				if (d.has("buff_id")) { StringName b = d["buff_id"]; if (!b.is_empty()) it.buff_id = b; }
				if (d.has("learn_skill")) { StringName ls = d["learn_skill"]; if (!ls.is_empty()) it.learn_skill = ls; }
				if (d.has("learn_artifact")) { StringName la = d["learn_artifact"]; if (!la.is_empty()) it.learn_artifact = la; }
				if (d.has("currency_tier")) it.currency_tier = int(d["currency_tier"]);
				if (d.has("breakthrough_bonus")) it.breakthrough_bonus = float(d["breakthrough_bonus"]);
				if (d.has("plantable")) it.plantable = bool(d["plantable"]);
				if (d.has("grow_seconds")) it.grow_seconds = int(d["grow_seconds"]);
				if (d.has("equip_slot")) it.equip_slot = Item::EquipSlot(int(d["equip_slot"]));
				if (d.has("attack_bonus")) it.attack_bonus = float(d["attack_bonus"]);
				if (d.has("defense_bonus")) it.defense_bonus = float(d["defense_bonus"]);
				if (d.has("speed_bonus")) it.speed_bonus = float(d["speed_bonus"]);
				if (d.has("elem_resist")) {
					Array ar = d["elem_resist"];
					for (int i = 0; i < ar.size() && i < 8; i++)
						it.elem_resist[i] = float(double(ar[i]));
				}
				_items[it.id] = it;
			}
			return;
		}
	}
	// Fallback: hardcoded items
	_register_items();
}

void ItemDatabase::_bind_methods() {
	// get_item returns const Item* which godot-cpp can't bind — only for C++ use
	ClassDB::bind_method(D_METHOD("get_item_count"), &ItemDatabase::get_item_count);
	ClassDB::bind_method(D_METHOD("has_item", "id"), &ItemDatabase::has_item);
	ClassDB::bind_method(D_METHOD("get_item_info", "id"), &ItemDatabase::get_item_info);
}

Dictionary ItemDatabase::get_item_info(const StringName &p_id) const {
	Dictionary d;
	const Item *it = get_item(p_id);
	if (!it) return d;
	d["id"] = it->id;
	d["name"] = it->name;
	d["description"] = it->description;
	d["type"] = (int)it->type;
	d["max_stack"] = it->max_stack;
	d["grade"] = it->grade;
	d["heal_amount"] = it->heal_amount;
	d["heal_pct"] = it->heal_pct;
	d["mana_amount"] = it->mana_amount;
	d["energy_amount"] = it->energy_amount;
	d["fullness_amount"] = it->fullness_amount;
	d["buy_price"] = it->buy_price;
	d["sell_price"] = it->sell_price;
	d["buff_id"] = it->buff_id;
	d["learn_skill"] = it->learn_skill;
	d["learn_artifact"] = it->learn_artifact;
	d["currency_tier"] = it->currency_tier;
	d["breakthrough_bonus"] = it->breakthrough_bonus;
	d["plantable"] = it->plantable;
	d["grow_seconds"] = it->grow_seconds;
	d["equip_slot"] = (int)it->equip_slot;
	d["attack_bonus"] = it->attack_bonus;
	d["defense_bonus"] = it->defense_bonus;
	d["speed_bonus"] = it->speed_bonus;
	Array elem_resist;
	for (int i = 0; i < 8; i++) elem_resist.push_back(it->elem_resist[i]);
	d["elem_resist"] = elem_resist;
	return d;
}

std::vector<StringName> ItemDatabase::get_plantable_ids() const {
	std::vector<StringName> out;
	for (int grade = 0; grade <= 3; grade++) {
		for (const KeyValue<StringName, Item> &kv : _items) {
			if (kv.value.plantable && kv.value.grade == grade) {
				out.push_back(kv.key);
			}
		}
	}
	return out;
}

void ItemDatabase::_register_items() {
	// ---- Consumables ----

	// 回春丹 — Healing Pill
	{
		Item pill;
		pill.id = "healing_pill";
		pill.name = LOC("回春丹");
		pill.description = LOC("以止血草炼就的入门丹药，恢复 30 点生命。");
		pill.type = Item::CONSUMABLE;
		pill.max_stack = 20;
		pill.grade = 1;
		pill.heal_amount = 30.0f;
		pill.buy_price = 30;
		pill.sell_price = 15;
		_items[pill.id] = pill;
	}

	// 聚气丹 — Qi Gathering Pill
	{
		Item pill;
		pill.id = "qi_pill";
		pill.name = LOC("聚气丹");
		pill.description = LOC("凝聚灵气的丹药，恢复 50 点灵力。");
		pill.type = Item::CONSUMABLE;
		pill.max_stack = 30;
		pill.grade = 1;
		pill.mana_amount = 50.0f;
		pill.buy_price = 40;
		pill.sell_price = 20;
		_items[pill.id] = pill;
	}

	// 筑基丹 — Foundation Pill
	{
		Item pill;
		pill.id = "foundation_pill";
		pill.name = LOC("筑基丹");
		pill.description = LOC("助人筑基的灵丹，突破时提升 20% 成功率（筑基期以下有效）。");
		pill.type = Item::CONSUMABLE;
		pill.max_stack = 5;
		pill.grade = 2;
		pill.breakthrough_bonus = 0.2f;
		pill.buy_price = 200;
		pill.sell_price = 100;
		_items[pill.id] = pill;
	}

	// ---- Materials ----

	// 灵石 — 四阶通用货币（下品/中品/上品/极品；拾取直入钱包不进背包）
	{
		Item stone;
		stone.id = "spirit_stone";
		stone.name = LOC("下品灵石");
		stone.description = LOC("蕴含灵气的晶石，修炼界的通用货币（下品）。1 中品 = 10 下品。");
		stone.type = Item::MATERIAL;
		stone.max_stack = 999;
		stone.currency_tier = 0;
		_items[stone.id] = stone;
	}
	{
		Item stone;
		stone.id = "spirit_stone_mid";
		stone.name = LOC("中品灵石");
		stone.description = LOC("灵韵更纯的灵石。1 中品 = 10 下品，1 上品 = 10 中品。");
		stone.type = Item::MATERIAL;
		stone.max_stack = 999;
		stone.grade = 1;
		stone.currency_tier = 1;
		_items[stone.id] = stone;
	}
	{
		Item stone;
		stone.id = "spirit_stone_high";
		stone.name = LOC("上品灵石");
		stone.description = LOC("高阶修士流通的灵石。1 上品 = 10 中品，1 极品 = 10 上品。");
		stone.type = Item::MATERIAL;
		stone.max_stack = 999;
		stone.grade = 2;
		stone.currency_tier = 2;
		_items[stone.id] = stone;
	}
	{
		Item stone;
		stone.id = "spirit_stone_peak";
		stone.name = LOC("极品灵石");
		stone.description = LOC("万中无一的灵石，多存于仙家洞府。1 极品 = 10 上品。");
		stone.type = Item::MATERIAL;
		stone.max_stack = 999;
		stone.grade = 3;
		stone.currency_tier = 3;
		_items[stone.id] = stone;
	}

	// 飞剑 — Flying Sword (flight artifact: 筑基御剑飞行必备，金丹以上无需借助)
	{
		Item sword;
		sword.id = "flying_sword";
		sword.name = LOC("飞剑");
		sword.description = LOC("低阶飞行法器。筑基期御之可短暂凌空飞行，持续消耗灵力；金丹之后肉身自飞，此物仅作代步。");
		sword.type = Item::KEY_ITEM;
		sword.max_stack = 1;
		sword.grade = 1;
		_items[sword.id] = sword;
	}

	// 铁剑 — Iron Sword (equipment: weapon)
	{
		Item sword;
		sword.id = "iron_sword";
		sword.name = LOC("铁剑");
		sword.description = LOC("凡铁铸就的长剑。装备：攻击+10。");
		sword.type = Item::EQUIPMENT;
		sword.equip_slot = Item::SLOT_WEAPON;
		sword.max_stack = 1;
		sword.attack_bonus = 10.0f;
		sword.buy_price = 150;
		sword.sell_price = 75;
		_items[sword.id] = sword;
	}

	// 护体法衣 — Protective Robe (equipment: armor)
	{
		Item robe;
		robe.id = "protect_robe";
		robe.name = LOC("护体法衣");
		robe.description = LOC("附有简单防护法阵的衣袍。装备：防御+8。");
		robe.type = Item::EQUIPMENT;
		robe.equip_slot = Item::SLOT_ARMOR;
		robe.max_stack = 1;
		robe.defense_bonus = 8.0f;
		robe.buy_price = 200;
		robe.sell_price = 100;
		_items[robe.id] = robe;
	}

	// ---- 花果山/东海之滨（design/world-map.md 东胜神洲补完）----

	// 仙桃 — 花果山桃林灵果（大回血+修为）
	{
		Item peach;
		peach.id = "xian_tao";
		peach.name = LOC("仙桃");
		peach.description = LOC("花果山桃林所结灵果，三千年一熟。食之回血 50%，修为+300。");
		peach.type = Item::CONSUMABLE;
		peach.max_stack = 10;
		peach.grade = 3;
		peach.heal_pct = 0.5f;
		peach.energy_amount = 300.0f;
		peach.buy_price = 500;
		peach.sell_price = 250;
		_items[peach.id] = peach;
	}

	// 身外化身残卷 — 水帘洞秘藏（使用习得神通「身外化身」）
	{
		Item scroll;
		scroll.id = "shen_wai_can_juan";
		scroll.name = LOC("身外化身残卷");
		scroll.description = LOC("水帘洞石壁暗格所藏残卷，记载齐天大圣成名神通。参悟可习得「身外化身」。");
		scroll.type = Item::CONSUMABLE;
		scroll.max_stack = 1;
		scroll.grade = 3;
		scroll.learn_skill = StringName("shen_wai_hua_shen");
		_items[scroll.id] = scroll;
	}

	// 定海神针铁 — 东海之滨镇海神铁（武器，重一万三千五百斤）
	{
		Item rod;
		rod.id = "ding_hai_shen_zhen";
		rod.name = LOC("定海神针铁");
		rod.description = LOC("大禹治水时测定江海深浅的神铁，重一万三千五百斤。装备：攻击+40。大圣归去后沉寂东海之滨。");
		rod.type = Item::EQUIPMENT;
		rod.equip_slot = Item::SLOT_WEAPON;
		rod.max_stack = 1;
		rod.grade = 2;
		rod.attack_bonus = 40.0f;
		_items[rod.id] = rod;
	}

	// 避水珠 — 东海龙宫秘藏（饰品：水元素抗性+20%，弱水不侵）
	{
		Item orb;
		orb.id = "bi_shui_zhu";
		orb.name = LOC("避水珠");
		orb.description = LOC("龙宫夜明珠，入水不溺。装备：水元素抗性+20%（北俱极寒/弱水可减）。");
		orb.type = Item::EQUIPMENT;
		orb.equip_slot = Item::SLOT_ACCESSORY;
		orb.max_stack = 1;
		orb.grade = 2;
		orb.elem_resist[3] = 0.2f; // ELEM_SHUI
		_items[orb.id] = orb;
	}

	// 千年珍珠 — 东海龙宫秘藏（消耗品：修为+2000，灵力全满）
	{
		Item pearl;
		pearl.id = "qian_nian_zhen_zhu";
		pearl.name = LOC("千年珍珠");
		pearl.description = LOC("蚌中孕珠，千年养灵。服之修为+2000，灵力回满。");
		pearl.type = Item::CONSUMABLE;
		pearl.max_stack = 3;
		pearl.grade = 3;
		pearl.energy_amount = 2000.0f;
		pearl.mana_amount = 999999.0f;
		_items[pearl.id] = pearl;
	}
	// ---- Wave3 秘境秘藏（古剑冢/大雁塔地宫/地心火窟/荒古冰墓，与 items.json 同值）----
	{
		Item it;
		it.id = "qing_feng_gu_jian";
		it.name = LOC("青锋古剑");
		it.description = LOC("古剑冢守灵的佩剑，千年剑气未散。装备：攻击+25。");
		it.type = Item::EQUIPMENT;
		it.equip_slot = Item::SLOT_WEAPON;
		it.max_stack = 1;
		it.grade = 2;
		it.attack_bonus = 25.0f;
		_items[it.id] = it;
	}
	{
		Item it;
		it.id = "she_li_zi";
		it.name = LOC("舍利子");
		it.description = LOC("大雁塔地宫供奉的佛骨舍利，佛光护体。装备：防御+20。");
		it.type = Item::EQUIPMENT;
		it.equip_slot = Item::SLOT_ACCESSORY;
		it.max_stack = 1;
		it.grade = 2;
		it.defense_bonus = 20.0f;
		_items[it.id] = it;
	}
	{
		Item it;
		it.id = "li_huo_zhu";
		it.name = LOC("离火珠");
		it.description = LOC("地心火窟火麟内丹所化，离火不侵。装备：火元素抗性+20%。");
		it.type = Item::EQUIPMENT;
		it.equip_slot = Item::SLOT_ACCESSORY;
		it.max_stack = 1;
		it.grade = 2;
		it.elem_resist[4] = 0.2f; // ELEM_HUO
		_items[it.id] = it;
	}
	{
		Item it;
		it.id = "xuan_bing_sui";
		it.name = LOC("玄冰髓");
		it.description = LOC("荒古冰墓万年玄冰的髓心，至阴至寒的天品灵材，可炼高阶丹药或售予坊市。");
		it.type = Item::MATERIAL;
		it.max_stack = 99;
		it.grade = 3;
		it.sell_price = 500;
		_items[it.id] = it;
	}

	// 玄冥归元丹 — 寒墨行宫 Boss「寒渊君」镇宫之宝（渡劫级丹，攻防+25% 900s 强于玄龙丹）
	{
		Item it;
		it.id = "xuan_ming_dan";
		it.name = LOC("玄冥归元丹");
		it.description = LOC("寒渊君镇宫之宝，北海玄冥之气炼就的渡劫灵丹。攻防+25%，持续 900s。");
		it.type = Item::CONSUMABLE;
		it.max_stack = 9;
		it.grade = 3;
		it.buff_id = "buff_xuan_ming";
		it.buy_price = 1500;
		it.sell_price = 300;
		_items[it.id] = it;
	}

	// ---- 后加物品兜底（与 items.json 同步，缺 DataLoader 时不得丢物品）----
	{
		Item it;
		it.id = "dan_zha";
		it.name = LOC("丹渣");
		it.description = LOC("炉火失控后炉底仅存的焦黑残渣，药性尽毁。聊胜于无，可售予坊市换一枚下品灵石。");
		it.type = Item::MATERIAL;
		it.max_stack = 99;
		it.sell_price = 1;
		_items[it.id] = it;
	}
	{
		Item it;
		it.id = "ding_hai_zhu";
		it.name = LOC("定海珠");
		it.description = LOC("东海龙宫藏珍阁镇阁之宝，龙王三太子私藏的上古定海神珠，澜沧止水、万水辟易。装备：水元素抗性+25%（强于避水珠）。");
		it.type = Item::EQUIPMENT;
		it.equip_slot = Item::SLOT_ACCESSORY;
		it.max_stack = 1;
		it.grade = 3;
		it.elem_resist[3] = 0.25f;
		_items[it.id] = it;
	}
	{
		Item it;
		it.id = "lei_wen_pei";
		it.name = LOC("雷纹佩");
		it.description = LOC("凌霄殿飞檐之上秘藏的雷纹玉佩，雷部天将遗物，佩之雷音不侵。装备：雷元素抗性+20%（雷兽雷弹、渡劫雷灾可减）。");
		it.type = Item::EQUIPMENT;
		it.equip_slot = Item::SLOT_ACCESSORY;
		it.max_stack = 1;
		it.grade = 2;
		it.elem_resist[6] = 0.2f;
		_items[it.id] = it;
	}
	{
		Item it;
		it.id = "long_gu";
		it.name = LOC("龙骨");
		it.description = LOC("上古巨兽骸骨，历经万年仍含龙元之力。玄龙丹主材（巨兽遗骸/玄冰窟）。");
		it.type = Item::MATERIAL;
		it.max_stack = 99;
		it.grade = 2;
		it.buy_price = 200;
		it.sell_price = 100;
		_items[it.id] = it;
	}
	{
		Item it;
		it.id = "pan_tao";
		it.name = LOC("蟠桃");
		it.description = LOC("王母娘娘蟠桃园仙果，九千年一熟，紫纹缃核。食之回血 100%，修为+5000，饱食+50。");
		it.type = Item::CONSUMABLE;
		it.max_stack = 3;
		it.grade = 4;
		it.heal_pct = 1.0f;
		it.energy_amount = 5000.0f;
		it.fullness_amount = 50.0f;
		_items[it.id] = it;
	}
	{
		Item it;
		it.id = "xuan_bing_shen";
		it.name = LOC("玄冰参");
		it.description = LOC("玄冰窟寒泉之畔所生参王，冰髓凝神，百邪不侵。玄龙丹主材；洞天可种（600s）。");
		it.type = Item::MATERIAL;
		it.max_stack = 99;
		it.grade = 2;
		it.plantable = true;
		it.grow_seconds = 600;
		it.buy_price = 80;
		it.sell_price = 40;
		_items[it.id] = it;
	}
	{
		Item it;
		it.id = "xuan_long_dan";
		it.name = LOC("玄龙丹");
		it.description = LOC("龙骨与玄冰参淬炼的渡劫灵丹。攻防+20%，持续 900s。");
		it.type = Item::CONSUMABLE;
		it.max_stack = 9;
		it.grade = 3;
		it.buff_id = "buff_xuan_long";
		it.buy_price = 1000;
		it.sell_price = 180;
		_items[it.id] = it;
	}
	{
		Item it;
		it.id = "zhan_tan_gong_de_xiang";
		it.name = LOC("旃檀功德香");
		it.description = LOC("大雷音寺遗址心猿石像座前供奉的功德香，旃檀佛光缭绕未散。服之修为+5000，全元素抗性+15%，持续 600s。");
		it.type = Item::CONSUMABLE;
		it.max_stack = 3;
		it.grade = 3;
		it.energy_amount = 5000.0f;
		it.buff_id = "buff_zhan_tan";
		it.sell_price = 800;
		_items[it.id] = it;
	}

	// ---- 草药（MATERIAL，design/alchemy.md 第二节）----

	auto herb = [&](const char *id, const char *name, const char *desc, int grade, int grow_s, int buy, int sell) {
		Item h;
		h.id = id;
		h.name = LOC(name);
		h.description = LOC(desc);
		h.type = Item::MATERIAL;
		h.max_stack = 99;
		h.grade = grade;
		// 全部可种植；成熟时间与品级解耦显式给出（凡 60s / 灵 180s / 地 600s 为惯例）
		h.plantable = true;
		h.grow_seconds = grow_s;
		h.buy_price = buy;
		h.sell_price = sell;
		_items[h.id] = h;
	};
	herb("zhi_xue_cao", "止血草", "最常见的药草，捣汁可止血生肌。回春丹主材；洞天可种（60s）。", 0, 60, 20, 10);
	herb("ju_ling_cao", "聚灵草", "叶脉含灵气脉络，凝聚天地灵气。聚气丹主材；洞天可种（60s）。", 0, 60, 25, 12);
	herb("bing_xin_lian", "冰心莲", "生于高寒之地的雪莲，触手生凉。冰心丹主材；洞天可种（180s）。", 2, 180, 30, 15);
	herb("chi_yan_hua", "赤焰花", "洞穴深处吞吐地火的红花。赤焰丹主材；洞天可种（180s）。", 2, 180, 35, 17);
	herb("jin_gang_teng", "金刚藤", "攀于绝壁的铁色藤蔓，坚逾精钢。金刚丹主材；洞天可种（180s）。", 2, 180, 35, 17);
	herb("wu_dao_cha", "悟道茶", "传说古修坐化处生出的茶树，一叶一悟。悟道丹主材；洞天可种（600s）。", 2, 600, 60, 30);
	herb("qian_nian_ling_zhi", "千年灵芝", "千年灵木根际所生紫芝，药力浑厚。大还丹主材；洞天可种（600s）。", 2, 600, 100, 50);

	// ---- 新丹药（CONSUMABLE，design/alchemy.md 第三节配方产物）----

	// 冰心丹 — 水抗 buff
	{
		Item pill;
		pill.id = "bing_xin_dan";
		pill.name = LOC("冰心丹");
		pill.description = LOC("服之百脉清凉，水寒不侵。水抗+15%，持续 300s（冰心莲炼就）。");
		pill.type = Item::CONSUMABLE;
		pill.max_stack = 10;
		pill.grade = 1;
		pill.buff_id = "buff_bing_xin";
		pill.buy_price = 120;
		pill.sell_price = 40;
		_items[pill.id] = pill;
	}

	// 赤焰丹 — 攻击 buff
	{
		Item pill;
		pill.id = "chi_yan_dan";
		pill.name = LOC("赤焰丹");
		pill.description = LOC("地火炼就，服之气血沸腾。攻击+15%，持续 300s（赤焰花炼就）。");
		pill.type = Item::CONSUMABLE;
		pill.max_stack = 10;
		pill.grade = 1;
		pill.buff_id = "buff_chi_yan";
		pill.buy_price = 120;
		pill.sell_price = 40;
		_items[pill.id] = pill;
	}

	// 金刚丹 — 防御 buff
	{
		Item pill;
		pill.id = "jin_gang_dan";
		pill.name = LOC("金刚丹");
		pill.description = LOC("金铁之气淬体，刀枪难伤。防御+20%，持续 300s（金刚藤炼就）。");
		pill.type = Item::CONSUMABLE;
		pill.max_stack = 10;
		pill.grade = 1;
		pill.buff_id = "buff_jin_gang";
		pill.buy_price = 120;
		pill.sell_price = 40;
		_items[pill.id] = pill;
	}

	// 悟道丹 — 修为
	{
		Item pill;
		pill.id = "wu_dao_dan";
		pill.name = LOC("悟道丹");
		pill.description = LOC("一叶一悟，豁然开朗。修为+200（悟道茶炼就）。");
		pill.type = Item::CONSUMABLE;
		pill.max_stack = 5;
		pill.grade = 2;
		pill.energy_amount = 200.0f;
		pill.buy_price = 80;
		pill.sell_price = 40;
		_items[pill.id] = pill;
	}

	// 大还丹 — 大回血+修为
	{
		Item pill;
		pill.id = "da_huan_dan";
		pill.name = LOC("大还丹");
		pill.description = LOC("生死人肉白骨。恢复 50% 生命，修为+100（千年灵芝+冰心莲炼就）。");
		pill.type = Item::CONSUMABLE;
		pill.max_stack = 5;
		pill.grade = 2;
		pill.heal_pct = 0.5f;
		pill.energy_amount = 100.0f;
		pill.buy_price = 300;
		pill.sell_price = 60;
		_items[pill.id] = pill;
	}

	// ---- 食物（design/cultivation-realms.md L166-179：凡人需进食/炼气效果120%/筑基辟谷转纯 buff）----
	{
		Item food;
		food.id = "brown_rice";
		food.name = LOC("糙米饭");
		food.description = LOC("凡间粗粮，聊以果腹。饱食度+15，防御+5%（600s）。");
		food.type = Item::CONSUMABLE;
		food.max_stack = 99;
		food.grade = 0;
		food.fullness_amount = 15.0f;
		food.buff_id = "buff_fullness_low";
		food.buy_price = 10;
		food.sell_price = 5;
		_items[food.id] = food;
	}
	{
		Item food;
		food.id = "dry_ration";
		food.name = LOC("干粮");
		food.description = LOC("行军口粮，耐饥顶饱。饱食度+25，攻击+5%（600s）。");
		food.type = Item::CONSUMABLE;
		food.max_stack = 50;
		food.grade = 0;
		food.fullness_amount = 25.0f;
		food.buff_id = "buff_fullness_mid";
		food.buy_price = 15;
		food.sell_price = 7;
		_items[food.id] = food;
	}
	{
		Item food;
		food.id = "spirit_rice";
		food.name = LOC("灵米");
		food.description = LOC("灵田所产，一粒抵三餐。饱食度+40，攻防+8%（900s）；洞天可种（180s）。");
		food.type = Item::CONSUMABLE;
		food.max_stack = 30;
		food.grade = 1;
		food.fullness_amount = 40.0f;
		food.buff_id = "buff_fullness_high";
		food.plantable = true;
		food.grow_seconds = 180;
		food.buy_price = 50;
		food.sell_price = 25;
		_items[food.id] = food;
	}

	// 人参果：五庄观镇观灵果（design/world-map.md 南赡部洲五庄观）
	{
		Item fruit;
		fruit.id = "ren_shen_guo";
		fruit.name = LOC("人参果");
		fruit.description = LOC("五庄观镇观灵果，三千年一熟。食之回血 80%，修为+800，攻防+15%（900s）。");
		fruit.type = Item::CONSUMABLE;
		fruit.max_stack = 9;
		fruit.grade = 4;
		fruit.heal_pct = 0.8f;
		fruit.energy_amount = 800.0f;
		fruit.fullness_amount = 100.0f;
		fruit.buff_id = "buff_ren_shen_guo";
		fruit.buy_price = 600;
		fruit.sell_price = 300;
		_items[fruit.id] = fruit;
	}

	// 芭蕉扇：铁扇公主之物（西牛贺洲火焰山，design/world-map.md「芭蕉扇开路」）
	{
		Item fan;
		fan.id = "ba_jiao_shan";
		fan.name = LOC("芭蕉扇");
		fan.description = LOC("铁扇公主之物，一扇风起火灭。使用得法宝（风刃+灭火开道）。");
		fan.type = Item::CONSUMABLE;
		fan.max_stack = 1;
		fan.grade = 2;
		fan.learn_artifact = StringName("ba_jiao_shan");
		_items[fan.id] = fan;
	}

	// 菩提心法残卷：斜月三星洞·菩提道统（使用习得被动「菩提心法」）
	{
		Item scroll;
		scroll.id = "pu_ti_xin_fa_juan";
		scroll.name = LOC("菩提心法残卷");
		scroll.description = LOC("三星洞菩提道统所传，参悟得被动「菩提心法」（全元素抗性+10%）。");
		scroll.type = Item::CONSUMABLE;
		scroll.max_stack = 1;
		scroll.grade = 2;
		scroll.learn_skill = StringName("pu_ti_xin_fa");
		_items[scroll.id] = scroll;
	}

	// 八卦炉残篇：化神境赐（使用得辅助法宝「八卦炉」，常驻攻+15%×系数）
	{
		Item scroll;
		scroll.id = "ba_gua_lu";
		scroll.name = LOC("八卦炉残篇");
		scroll.description = LOC("兜率宫八卦炉残片所化，炉中六丁神火余温犹存。使用得法宝（辅助·攻+15%）。化神境赐。");
		scroll.type = Item::CONSUMABLE;
		scroll.max_stack = 1;
		scroll.grade = 2;
		scroll.learn_artifact = StringName("ba_gua_lu");
		_items[scroll.id] = scroll;
	}

	// 捆仙绳残篇：炼虚境赐（使用得攻击法宝「捆仙绳」，瞬身锁敌束缚一击）
	{
		Item scroll;
		scroll.id = "kun_xian_sheng";
		scroll.name = LOC("捆仙绳残篇");
		scroll.description = LOC("惧留孙捆仙绳仿品图谱，金丝绞成，仙神难脱。使用得法宝（攻击·瞬身锁敌束缚一击）。炼虚境赐。");
		scroll.type = Item::CONSUMABLE;
		scroll.max_stack = 1;
		scroll.grade = 2;
		scroll.learn_artifact = StringName("kun_xian_sheng");
		_items[scroll.id] = scroll;
	}

	// 定风珠残篇：合体境赐（使用得辅助法宝「定风珠」，常驻风抗+30%×系数）
	{
		Item scroll;
		scroll.id = "ding_feng_zhu";
		scroll.name = LOC("定风珠残篇");
		scroll.description = LOC("灵吉菩萨定风珠余晖所凝，赑风近身自息。使用得法宝（辅助·风抗+30%）。合体境赐。");
		scroll.type = Item::CONSUMABLE;
		scroll.max_stack = 1;
		scroll.grade = 2;
		scroll.learn_artifact = StringName("ding_feng_zhu");
		_items[scroll.id] = scroll;
	}

	// ---- 新版图与新副本秘藏兜底 ----
	{
		Item item;
		item.id = "xue_sha_zhu";
		item.name = LOC("血煞珠");
		item.description = LOC("血海修罗王本命所凝的天品煞珠，赤光凛冽、焚血难侵。装备：攻击+18，火元素抗性+25%。");
		item.type = Item::EQUIPMENT;
		item.max_stack = 1;
		item.grade = 3;
		item.equip_slot = Item::SLOT_ACCESSORY;
		item.attack_bonus = 18.0f;
		item.elem_resist[4] = 0.25f;
		_items[item.id] = item;
	}
	{
		Item item;
		item.id = "jiu_zhuan_jin_dan";
		item.name = LOC("九转金丹");
		item.description = LOC("太上老君兜率火府九转丹成，紫气东来。服之修为+12000，回血 100%，回满灵力/仙元。");
		item.type = Item::CONSUMABLE;
		item.max_stack = 5;
		item.grade = 3;
		item.heal_pct = 1.0f;
		item.mana_amount = 999999.0f;
		item.energy_amount = 12000.0f;
		item.sell_price = 1200;
		_items[item.id] = item;
	}
	{
		Item item;
		item.id = "tai_qing_huo_lian";
		item.name = LOC("太清火莲");
		item.description = LOC("兜率火府炉心凝结的太清神火莲，历经九转不灭，乃炼制仙丹与神器的天品珍材。");
		item.type = Item::MATERIAL;
		item.max_stack = 99;
		item.grade = 3;
		item.sell_price = 1000;
		_items[item.id] = item;
	}
	{
		Item item;
		item.id = "bi_du_zhu";
		item.name = LOC("碧毒珠");
		item.description = LOC("盘丝古洞盘丝大仙所藏毒瘴灵珠，碧光幽邃、百毒难侵。装备：防御+10，木元素抗性+25%。");
		item.type = Item::EQUIPMENT;
		item.max_stack = 1;
		item.grade = 2;
		item.equip_slot = Item::SLOT_ACCESSORY;
		item.defense_bonus = 10.0f;
		item.elem_resist[2] = 0.25f;
		_items[item.id] = item;
	}
	{
		Item item;
		item.id = "kun_peng_yu";
		item.name = LOC("鲲鹏羽");
		item.description = LOC("北俱芦洲鲲鹏遗墟所遗翎羽，蕴含罡风本源。装备：攻击+12，风元素抗性+30%。");
		item.type = Item::EQUIPMENT;
		item.max_stack = 1;
		item.grade = 3;
		item.equip_slot = Item::SLOT_ACCESSORY;
		item.attack_bonus = 12.0f;
		item.elem_resist[7] = 0.3f;
		_items[item.id] = item;
	}
	{
		Item item;
		item.id = "gui_xu_xuan_jia";
		item.name = LOC("归墟玄甲");
		item.description = LOC("归墟玄龟背甲炼制的玄青宝甲，重水难侵。装备：防御+24，水元素抗性+20%。");
		item.type = Item::EQUIPMENT;
		item.max_stack = 1;
		item.grade = 2;
		item.equip_slot = Item::SLOT_ARMOR;
		item.defense_bonus = 24.0f;
		item.elem_resist[3] = 0.2f;
		_items[item.id] = item;
	}
	{
		Item item;
		item.id = "peng_lai_xian_lu";
		item.name = LOC("蓬莱仙露");
		item.description = LOC("蓬莱仙岛琼花玉蕊凝成的仙露。服之回血 75%，恢复 300 灵力，修为+600。");
		item.type = Item::CONSUMABLE;
		item.max_stack = 10;
		item.grade = 2;
		item.heal_pct = 0.75f;
		item.mana_amount = 300.0f;
		item.energy_amount = 600.0f;
		item.sell_price = 260;
		_items[item.id] = item;
	}
	{
		Item item;
		item.id = "huo_lin_bao_jia";
		item.name = LOC("火麟宝甲");
		item.description = LOC("以龙骨与赤焰灵华锻就的赤金战甲。装备：防御+32，火元素抗性+20%。");
		item.type = Item::EQUIPMENT;
		item.max_stack = 1;
		item.grade = 2;
		item.equip_slot = Item::SLOT_ARMOR;
		item.defense_bonus = 32.0f;
		item.elem_resist[4] = 0.2f;
		_items[item.id] = item;
	}
	{
		Item item;
		item.id = "tai_qing_xian_yi";
		item.name = LOC("太清仙衣");
		item.description = LOC("太清神火莲与玄冰髓交织而成的天品仙衣，万法莫沾。装备：防御+52，水/火/雷元素抗性各+15%。");
		item.type = Item::EQUIPMENT;
		item.max_stack = 1;
		item.grade = 3;
		item.equip_slot = Item::SLOT_ARMOR;
		item.defense_bonus = 52.0f;
		item.elem_resist[3] = 0.15f;
		item.elem_resist[4] = 0.15f;
		item.elem_resist[6] = 0.15f;
		_items[item.id] = item;
	}
	{
		Item item;
		item.id = "zi_xiao_shen_lei_jian";
		item.name = LOC("紫霄神雷剑");
		item.description = LOC("紫霄雷池九天雷尊所掌天品神剑，剑出惊雷万钧。装备：攻击+68，雷元素抗性+25%。");
		item.type = Item::EQUIPMENT;
		item.max_stack = 1;
		item.grade = 3;
		item.equip_slot = Item::SLOT_WEAPON;
		item.attack_bonus = 68.0f;
		item.elem_resist[6] = 0.25f;
		_items[item.id] = item;
	}
	{
		Item item;
		item.id = "zhu_xian_gu_jian";
		item.name = LOC("诛仙古剑");
		item.description = LOC("以太清火莲与上古龙骨熔铸的无上天品凶剑，锋芒破尽仙凡。装备：攻击+80。");
		item.type = Item::EQUIPMENT;
		item.max_stack = 1;
		item.grade = 3;
		item.equip_slot = Item::SLOT_WEAPON;
		item.attack_bonus = 80.0f;
		_items[item.id] = item;
	}
}

const Item *ItemDatabase::get_item(const StringName &p_id) const {
	const Item *found = _items.getptr(p_id);
	return found;
}

} // namespace godot
