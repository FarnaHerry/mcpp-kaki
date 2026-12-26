# 任务系统

任务闭环由 `QuestSystem`（C++，GameManager 持有）、`data/quests.json`、`NarrativeNode.quest_id` 和 GameMenu 任务页组成。

## 定义格式

```json
{
  "id": "herb_gathering",
  "title": "采集止血草",
  "giver": "采药人",
  "description": "任务详情",
  "min_realm": 0,
  "objective": {
    "type": "collect",
    "target": "zhi_xue_cao",
    "count": 3,
    "consume": true
  },
  "rewards": {
    "cultivation": 40,
    "spirit_stones": 15,
    "items": { "qi_pill": 1 }
  },
  "offer_lines": ["未接取时逐行播放，末行后接取"],
  "active_lines": ["进行中提示"],
  "ready_lines": ["可交付文本，末行后发奖"],
  "done_lines": ["完成后再交谈"]
}
```

- `objective.type="kill"`：`target` 为 `data/enemies.json` 的敌人 id；玩家击杀后推进。
- `objective.type="collect"`：`target` 为物品 id；进度取背包实际数量，`consume=true` 时交付扣除目标物。
- `spirit_stones` 以下品灵石为计价单位，直接进入 CurrencySystem 钱包。
- JSON 不可用时保留与首批内容相同的硬编码兜底。

## 状态与持久化

状态为 `0 未接取 / 1 进行中 / 2 可交付 / 3 已完成`。GameMenu 只列已接取任务，显示目标、进度、发布人和奖励。

存档位于 `data["quests"]`：每个任务保存状态与进度。读档和跨场景旅行都经 GameManager 同一恢复入口；采集进度在恢复后按背包数量校准。完成态是奖励幂等边界，重复对话或调用交付不会再次发奖。背包无法容纳奖励时，本轮已加入的奖励物会回滚，修为、灵石与任务物均不变。

## 场景接入与测试

`WorldCommon.spawn_quest_npc(root, pos, quest_id)` 创建任务 NPC。落霞村当前有王村长「村外除患」和采药人「采集止血草」。

```bash
./scripts/build_mcpp.sh
godot --headless --path . --script scripts/test_quest_system.gd
```

测试覆盖真实 NPC 对话、两类目标、任务物减少、满背包失败保护、奖励幂等、存读档、真实跨洲恢复和菜单导航。
