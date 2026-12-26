# AGENTS.md

本文件是所有 AI 编码助手在本仓库工作的统一指南。项目说明与开发约定统一在此维护，`CLAUDE.md` 仅通过 `@AGENTS.md` 引用本文件。

## Project Overview

修仙题材的 2D 动作游戏，类银河恶魔城（Metroidvania）风格。Godot 4.7 项目，所有游戏逻辑用 C++ GDExtension 编写，不使用 GDScript。

## Game Design

- **类型**: 修仙 × ACT，银河恶魔城式关卡设计
- **核心特征**: 2D 横版动作战斗，互联地图，能力门控探索
- **世界观**: 修仙体系 —— 境界突破、功法修炼、法宝、丹药、灵气融入玩法
- **分辨率**: 480×270 内部分辨率，canvas_items stretch 到 1920×1080

## Key Project Settings

- **Engine**: Godot 4.7 (config_version=5)
- **Renderer**: gl_compatibility (2D)
- **Display**: 渲染 480×270（**16:9 固定基准**，非 16:9 的 16:10/3:2/4:3/21:9 由 aspect=keep 居中黑边兼容，不延伸视野）→ 窗口，canvas_items stretch + aspect=keep + 分数倍缩放（填满无黑边）；**渲染分辨率与窗口大小解耦**（普通游戏语义）；设置页分辨率行=原生分辨率（全窗口模式可调：窗口/无边框全屏=窗口尺寸、独占全屏=显示模式）
- **Texture filter**: Nearest (pixel art)
- **Project name**: `mcpp-kaki`

## Build / Development

This project uses **mcpp** as its build system. CMake is no longer required.

```bash
# Build (mcpp fetches the godot-cpp dependency on first run + copies .so files to bin/)
./scripts/build_mcpp.sh

# Output: bin/libmcpp-kaki.linux.editor.x86_64.so
#         bin/libmcpp-kaki.linux.template_debug.x86_64.so

# Run game (display needed to render; --headless still loads the GDExtension)
godot
```

### Manual build steps

If you prefer to run the steps separately:

```bash
# 1. Build the GDExtension shared library with mcpp
mcpp build

# 2. Copy the resulting library to bin/ where Godot expects it
cp target/x86_64-linux-gnu/*/bin/libmcpp-kaki.so \
   bin/libmcpp-kaki.linux.template_debug.x86_64.so
```

### Build requirements

- **mcpp** must be installed and have a toolchain available。项目固定 **llvm@22.1.8**（mcpp.toml `[toolchain] default`）——gcc 16 拒绝 GMF 头文件自导入本模块（player.h/game_manager.h 模式，`module already imported`），clang 接受；勿切回 gcc。
- godot-cpp comes from mcpp packages: **`compat:godot-cpp@10.0.0`** (Godot 4.7 pre-generated bindings — no Python/SCons/submodule; header include path for plain .cpp) and **`mcpplibs.mwrap.godot_cpp@10.0.0`** (C++23 module layer, engine-api 4.7: the 6 `.cppm` interfaces use `import mcpplibs.mwrap.godot_cpp;` + `#include <godot-cpp-m/macros.h>` for GDCLASS etc.; HashMap/HashSet are NOT re-exported by the module — keep textual `#include <godot_cpp/templates/hash_*.hpp>`). Builds once into mcpp's global cache; clean rebuilds reuse it. **2026-10-30 升级**：旧组合 `compat:godot-cpp@10.0.0-rc1` + `godotengine:godot-cpp-m@10.0.0-rc1`（Godot 4.6）已废弃——`godot-cpp-m` 没有 10.0.0 发布，4.7 的模块层换包名为 `mcpplibs.mwrap.godot_cpp`（`import godot_cpp;` → `import mcpplibs.mwrap.godot_cpp;`，宏头 `<godot-cpp-m/macros.h>` 两者都发，无需改）。
- 4.7 API 漂移（升级时踩到的两处，均已在源码修好）：`Math_PI`/`Math_TAU` 宏删除 → 改用 `godot::Math::PI` / `godot::Math::TAU`；`Math::linear2db/db2linear` → `Math::linear_to_db/db_to_linear`。
- **`mcpplibs.mwrap` 包首次安装会超时**（2026-10-30 实测 `mcpp 2026.10.29.1`）：`mcpp build` 内置的
  provider install 有进度/进程 deadline，走镜像下载 ~32s 后被 SIGKILL（`exit 124`，
  `xlings install_packages failed … exceeded its progress/process deadline`），重试同样失败。
  绕法：用 mcpp 自带的 xlings 手动装（几秒完成，装进同一个 store，之后 `mcpp build` 正常）：
  ```bash
  XLINGS_HOME=/home/farna/.mcpp/registry XLINGS_PROJECT_DIR=$PWD \
    /home/farna/.mcpp/registry/bin/xlings install mcpplibs.mwrap:godot_cpp@10.0.0 -y
  ```
- The default target is `template_debug` for development, matching Godot 4.7.
- mcpp build artifacts live in `target/` and are ignored by git.
- **mcpp 依赖 BMI 布局回归 + 自愈（跨版本须保留）**：mcpp 把**依赖包**的模块 BMI 输出到
  `target/<triple>/<fp>/pcm.cache/<ns>.<pkg>/`（如 `mcpplibs.mwrap.godot_cpp/godot_cpp.pcm`；旧包时代是
  `godotengine.godot-cpp-m/godot_cpp.pcm`），
  却仍只把扁平 `pcm.cache` 传给 clang `-fprebuilt-module-path` → 普通 `.cpp` 里
  `import mcpp_kaki.xxx;` 报 `failed to find module file for module 'godot_cpp'`
  （clang 找不到传递依赖的 BMI）。`scripts/build_mcpp.sh` 已内置 **BMI 扁平化桥接**：
  首次 `mcpp build` 失败 → 把子目录 `.pcm` 软链到扁平层 → 重试一次（幂等）。
  **实测 2026-10-17：`mcpp 2026.10.17.1` 仍未修复**（裸 `mcpp build` 41 个同类错误；新指纹目录
  `1b9e9f67eab9f33d` 布局与 10.8.1 完全一致 → 桥接自愈后构建成功、`bin/*.so` 更新、玩家 39 +
  敌人 50 断言全绿）。**2026-10-30 复测 `mcpp 2026.10.29.1` 同样未修复**（升级 4.7 后新指纹
  `589bd819c09410f8`，首轮报 `unknown type name 'ComboChain'`/`'CultivationSystem'` 等，桥接扁平化 2 个
  依赖 BMI 后重试通过）。**升级 mcpp 时不要删这段桥接**：只有当上游把嵌套 BMI 目录一并加入
  `-fprebuilt-module-path`（或改回扁平输出）后才能移除。无子目录时不做任何事，属无害残留。
  （另注：新版 mcpp 会重写 `mcpp.lock` 依赖 hash——属预期，勿手动回退）

GDExtension is registered via `mcpp_kaki.gdextension` at project root (entry symbol: `mcpp_kaki_library_init`) and explicitly referenced in `project.godot` via `[native_extensions] paths=["res://mcpp_kaki.gdextension"]`.

**Important**: C++ classes cannot be placed directly in `.tscn` files due to GDExtension registration timing. Use `scripts/bootstrap.gd` (`call_deferred` + `ClassDB.instantiate`) to create C++ nodes at runtime. All game logic remains in C++ — the bootstrap only handles node creation.

## Architecture

### Design Principles

- **组合优于继承**: Godot Node 组合 + Component 模式
- **数据驱动**: 角色属性、敌人、物品用 Godot `.tres` (Resource) 定义，C++ 只读
- **信号解耦**: 系统间通过全局 `SignalBus` autoload 通信

### Directory Structure

```
src/              # C++ 源码 (GDExtension)
  register_types.cpp/h  # 入口，注册所有 class
  core/            # 纯 C++ 系统 (CultivationSystem, AbilityManager, etc.)
  nodes/           # Godot Node 派生类 (Player, Enemy, CameraRoom2D, etc.)
  combat/          # 战斗逻辑 (HitBox, HurtBox, CombatSystem)
  cultivation/     # 修仙数据定义
  inventory/       # 物品/背包数据
  utils/           # 工具类 (StateMachine, InputBuffer, SignalBus)
  resources/       # Godot Resource 绑定
scenes/           # Godot .tscn 场景文件
resources/        # .tres 数据定义 (items, enemies, abilities)
assets/           # 美术/音频/字体
bin/              # 编译产物 (.so)，gitignored
```

### Currently Implemented

- **`StateMachine<Owner>`** (`src/utils/state_machine.h`) — Generic FSM template, used by Player and Enemy
- **`InputBuffer`** (`src/utils/input_buffer.h`) — Input buffering for responsive platforming
- **`TXT()`** (`src/utils/text.h`) — 统一文本编码包装（所有字符串字面量必须用它，禁直接 `String("...")`，否则中文乱码）
- **`Player`** (`src/nodes/player.h/cpp`) — 8 states: Idle, Run, Jump, Fall, WallCling, Dash, Attack, Fly
  - Variable jump height, coyote time, jump buffering, wall slide/jump, air dash
  - 飞行：空中再按跳进入，方向键全向渐加速，速度随境界；筑基需飞剑+耗灵力（10/s），金丹+无条件；攻击/冲刺后自动恢复飞行（was_flying）
  - HitBox (layer 5) + HurtBox (monitors layer 6) for combat
  - 本命法宝：温养 120%→150% → 渡劫觉醒 200%，飞升后锁定；**境界授予映射已外抽 `data/grants.json`（session 023）**——炼气→真仙跨门槛授予的功法/技能(+槽)/法宝/被动/残篇物品表驱动（`ensure_grants_loaded`，8 境条目），player.cpp 原 if 链逐字保留为兜底路径；机制行为（辟谷/洗髓/本命觉醒/扩槽/空槽判定）留码
  - **动作素材（v3 白衣仙子剑仙 9 态，2026-11-20）**：像素动作帧程序化生成（`tools/pixelart/`）+ 引擎接线（`scripts/art/player_visual.gd`）——详见「玩家动作素材」条
- **玩家动作素材** (`assets/textures/player/` + `tools/pixelart/` + `scripts/art/player_visual.gd` + `scripts/test_player_visual.gd`) — **首个非程序化素材**：32×32 帧格 / 锚点 (16,29)=描边底 / 只画朝右（`flip_h` 出朝左）/ 29 帧覆盖 Player FSM 全 9 态（idle 4·run 6·jump 2·fall 2·wall_cling 2·dash 2·attack 5·fly 4·meditate 2）
  - **白衣仙子主角 v3（2026-11-20）**：女性剑仙——墨蓝垂腰长发/半挽小髻、淡金玉簪、青色大眼、雪白交领广袖仙衣、层叠长裙与淡青飘带；常态背剑、攻击持剑、飞行御剑。`player_sprites.py` 重画头/衣/裙/广袖与调色板，9 态 29 帧和引擎契约不变
  - **生成侧**：`tools/pixelart/pixel_lib.py`（像素画布 + 统一收尾：右上暗/上缘亮/下缘沉 + 描边 + `seal_holes` 封细缝）+ `player_sprites.py`（姿势表 → 单帧 PNG + **图集「每状态一行」** 192×288 + manifest）+ `validate.py`（7 类断言：细缝/贴边/锚点/帧间位移/首末帧/确定性/用色）+ `ascii_view.py`（无图像输入时的 ASCII 目视）；**确定性红线**：同参数 bit-identical，重跑 `git diff` 必须为空
  - **契约**：引擎只读 `manifest.json`（frame_size/anchor/sheet_cols/states{row,count,fps,loop}），不认识生成器 → 手工/AI 素材给同构 manifest 即可无缝替换
  - **接线**：`PlayerVisual`(Sprite2D) 由 `WorldCommon.setup` 幂等挂载；态名=`get_state_name()`、朝向=`get_facing_direction()`（**C++ 新增绑定**，朝向是 C++ 事实：输入反转/贴墙/击退都会改，脚本重算必脱节）；run 帧率随水平速度缩放；非循环态停末帧；未知态兜底 idle；**素材缺失则 `attach()` 返回 null，程序化 Polygon2D 占位原样保留**（占位只隐藏不删除——测试与心魔镜像取色仍在读它）
  - **导入**：`project.godot [importer_defaults]` 统一 无损/无 mipmap/关 Detect 3D（`.import` 已入库）+ 项目 Nearest 过滤；预览大图放 `docs/art/`（含 `.gdignore` 不入引擎）；**改 PNG 后直接 `godot` 不会重导入，会继续读 `.godot/imported` 旧缓存——先跑 `godot --headless --editor --import`**
  - **踩过的坑**：①`_region()` 曾用 `texture`（已被换成 AtlasTexture）当图集源 → 图集嵌套（harness 抓到，改用独立 `_sheet`）②接地态不许用正向 `bob`（会把脚踩到锚点下方 → 悬空/陷地，校验器锚点断言把关）③腿的 3px 方刷末端会多占 1 行（越过脚底）④单像素锯齿飘带/叉腿会夹出 1px 封闭缝（成品成黑点）——已由 `seal_holes` + 校验器双重把关
- **敌人动作素材** (`assets/textures/enemy/` + `tools/pixelart/enemy_sprites.py` + `scripts/art/enemy_visual.gd` + `scripts/test_enemy_visual.gd`) — **4 原型 × 5 状态 = 80 帧**，统一 **48×48** 帧格 / 图集 240×960（5 列 × 20 行，每 (原型,状态) 一行）/ 每原型一个锚点（melee/ranged 41·flying 37·boss 43 = 描边底）
  - **原型判定**：`boss > flying > ranged > melee`（读 `is_boss/is_flying/is_ranged` 属性）→ **68 个敌人定义共用 4 套素材**，生成器不认识任何具体 id；`data/enemies.json` 加怪自动落到某原型
  - **中性灰阶 + 引擎染色**：素材画成灰阶（形状靠明度读），运行期按 `get_def_color()` 染 **0.45 中性底 + 0.55×定义色**（保住明暗层次）——纯彩素材一染就脏，纯灰又丢色相
  - **接线三要点（都被现有代码形状逼出来）**：①素材挂在 **`Polygon2D` 子节点**下（不是敌人根下）→ 自动继承 `make_elite` ×1.15/×1.3 与 **12 处场景脚本直改的 ×1.3~×2.4**，以及根 modulate（精英词缀染/威压压灰），**零调用点改动**②占位方块用**清空 polygon** 而非 `visible=false` 停画（visible 会被子节点继承，会把素材一起藏掉；清空保留节点/scale/color 语义，`test_elite` 的 ×1.15 断言不受影响）③按 `定义尺寸.y / manifest.sil_height` **等比缩放到碰撞块**，视觉大小与碰撞一致（否则攻击看起来打空）
  - **C++ 新增绑定**：`Enemy.get_state_name()` + `Enemy.get_facing_direction()`（态名/朝向是 C++ 事实，脚本只做「态名→图集帧」映射）；FSM 8 态 → 素材 5 态（patrol/chase/flee→walk，boss_special→attack）
  - **工具链生成器无关**：`validate.py`/`ascii_view.py` 改吃统一 `iter_assets()` 契约（玩家套也接了），两套素材共用 7 类断言与 ASCII 目视；`validate.py --module enemy_sprites`
  - **敌人套踩过的坑**：接地态不许正向 bob（每帧至少一条腿 dy=0）；**1px 细节会被描边吃成黑线**（角/爪/牙/背刺一律 ≥2px）；Boss 头牙/飞行尾摆/爪前伸越帧边（统一「夹住前伸」而非缩整体）；**死亡不能靠一直下沉**（Boss 基线 44→42 留倒地空间，改以塌+腿外张表达）；**`bool(null)` 在本版 Godot 抛异常**（读 is_boss 等属性要类型安全取值）；**幂等守卫要找对层级**（素材在占位下，`get_node_or_null` 若查敌人根会重复挂载——harness 抓到，补 `find_visual()`）⑤`_region()` 误把当前 AtlasTexture 当新图集会嵌套采空——独立 `_sheet` 固定引用原图集；`test_enemy_visual.gd` 现覆盖 **68 定义全挂载可见 + 4 原型全状态全帧无嵌套**
- **世界素材扩展（2026-11-20）** — 全走 `tools/pixelart/` 确定性生成 + `scripts/art/` manifest 接线：**49 物品独立图标**（ItemPickup `_create_visual` 挂载，品级染/GradeBeam 保留）；**9 灵植×生长4+枯萎1**（轮询 is_harvested）；**8 类 NPC×4**（TownNpc/ShopKeeper/NarrativeNode，名字/气泡/overlay 保留）；**10 类设施/44 帧**（通用 prop_visual，云游阵 inactive/active，定制门 opt-out）；**12 种地形 tile**（Polygon2D 几何不动，独立 tile+UV repeat——**不能用 AtlasTexture 平铺，会采到相邻图块**）；**8 类弹体/32 帧**（Projectile `element` 已注册属性）；**8 类技能 FX/40 帧**（普攻 PlayerVisual attack + SkillSystem EffectKind 驱动，末帧回收）；**12 套 480×270 背景**（WC.setup/洞天/Portal 进房，CanvasLayer -100）；**GridList 49 物品格内图标**（背包/仓库/商店，item_id→独立 PNG，非物品纯文字）。新增 `test_world_art/test_prop_visual/test_terrain_visual/test_combat_art/test_grid_item_icons/test_skill_fx/test_background_visual.gd`；旧掉落/采集/城镇/商店/云游/洞天/世界/技能/剧情回归全绿。天气过渡与建筑动画仍可后续精修
- **环境与渡劫动态素材（2026-11-20）** — `environment_sprites.py` 确定性生成 **7 类/38 帧 32×32 循环 FX**（岩浆/极寒/弱水/罡风/雷警/劈落/三灾护体）；`environment_visual.gd` 按碰撞矩形或 Polygon2D 边界裁切平铺，只有帧号变化才更新纹理；FireZone/ColdZone/NoFlyZone `_ready` 自动接线，云海罡风与预警/劈落雷柱共用组件，TribulationController 挂玩家三灾层并在结束/战死清理、雷柱命中时 `set_struck`；纯表现不改伤害/碰撞，素材缺失保留占位。矮岩浆 tile 从源帧底部取样，防只显示余烬；`test_environment_visual.gd` 12 断言，渡劫/云海/火窟/北俱/冰墓/龙宫/寒墨行宫回归全绿，西牛贺洲实机截图验收
- **三层视差背景（2026-11-20）** — `background_sprites.py` 将 12 套 480×270 背景拆为天空/中景/近景透明层，同时保留原合成 `bg_*.png`（重跑生成器后原图逐像素不变，作预览与缺层回退）；`background_visual.gd` 在 CanvasLayer -100 内保留 `BackgroundImage` 天空并挂 `BackgroundMid/BackgroundNear`，`parallax_layer.gd` 以 3×480px 水平循环实现 0.12×/0.28× 相机横移视差，不拦截输入、不做纵向漂移；WC.setup/洞天/Portal 进房全覆盖，`test_background_visual.gd` 8 断言（12 套分层/速率/回卷/Portal），主场景实机移动截图验收
- **`Enemy`** (`src/nodes/enemy.h/cpp`) — 6 states: Idle, Patrol, Chase, Attack, Hurt, Death
  - 种类标志：近战/远程（Projectile）/飞行/Boss（多阶段）；**Boss ×5 血量幂等补偿**：`.tscn` 直摆 is_boss 在 _ready 前生效，脚本 add_child 后再 `set("is_boss")` 的由 `set_is_boss` 实现体 `_apply_boss_hp_scale()` 补偿（`_boss_hp_scaled` 幂等；之后脚本再显式 set max_health 以显式值为准）
  - **定义数据化（session 020）**：`EnemyDatabase`（`src/core/enemy_database.*`，纯 static ensure_loaded，JSON 优先+硬编码兜底 42 条）+ `data/enemies.json`；Enemy 注册属性 `enemy_id`/`drop_table`——`set_enemy_id` 自动应用定义（属性/中文名/realm/flags/color/size，boss 最后 set 保 ×5 顺序无关），`get_def_color/get_def_size`；GDScript 生成走 `WorldCommon.spawn_enemy_by_id(root,pos,id)`，旧 `spawn_enemy` 保留（测试在用）
- **`DropSystem`** (`src/core/drop_system.h/cpp`) — 所有掉落物的唯一入口。**v2（session 020）**：drops.json 重构 `"tables"` 命名表（现 **18 表**——随大雷音寺/藏珍阁/寒墨行宫等新秘境逐轮扩充，老平铺格式兼容层保留）；条目 `min_realm` 境界门槛（金丹怪起掉中品灵石/炼虚上品/真仙极品）；`_do_spawn_drops(pos,drop_table,is_boss,is_ranged,is_flying,realm)` 三级回退（命名表→类别兜底→硬编码）；Boss 专属表族（螭龙/白猿/镇守将/巨灵神/玄冥 + 剑冢守灵/守塔金刚/地心火麟/万年冰魄 + 心猿石像/龙王三太子/寒渊君，命名表必掉秘藏）；连接 `elite_killed(pos,tier,realm)` 追加 roll elite 表 tier 次。**掉落挂点（session 021 修）**：`spawn_drop` 挂到**玩家当前父节点**（Portal 房间/洞天内击杀 → 挂进房间同层，ItemPickup 跨父节点拒拾取不再漏捡）；找不到玩家退回场景根
- **秘境副本×7（session 021 起，Portal 房间模式 + 命名掉落表必掉秘藏）** — **古剑冢**（东胜神洲断崖 x=3650：剑灵/锈剑傀儡，精英·狂暴守剑台，**剑冢守灵** Boss realm3 必掉 **青锋古剑 qing_feng_gu_jian** 攻+25 地品武器）；**大雁塔地宫**（南赡部洲长安 x=1650 坊市与五庄观之间：塔妖×3/烛幽灵×2 飞行，精英·狂暴塔妖守佛龛，**守塔金刚** Boss realm7 HP900 必掉 **舍利子 she_li_zi** 防+20 地品饰品）；**地心火窟**（西牛贺洲火焰山 x=800：三段岩浆 FireZone 跳跃（芭蕉扇可灭），火髓兽/熔岩傀儡·厚甲，**地心火麟** Boss realm5 HP700 必掉 **离火珠 li_huo_zhu** 火抗20% 地品饰品）；**荒古冰墓**（北俱芦洲玄冰高原 x=2280：IceZone 冰面+ColdZone 极寒，冰尸/寒螭，**万年冰魄** Boss realm9 必掉 **玄冰髓 xuan_bing_sui** 天品材料售500）；**大雷音寺遗址**（南赡部洲 x=2450，佛门废寺：扫地僧傀×3/诵经兽×2，精英·狂暴护法金刚守高台，**心猿石像** Boss realm7 HP4950 必掉 **旃檀功德香 zhan_tan_gong_de_xiang** 修为+5000+全元素抗性15% 600s 天品消耗）；**龙宫藏珍阁**（东海龙宫深处二层，入口在龙宫内镇守将身后 x=438：巡珍鲛卫×2/珠母精×2 远程水弹，精英·厚甲镇阁巨鼋守贝台，**龙王三太子** Boss realm8 HP5500 必掉 **定海珠 ding_hai_zhu** 水抗25% 天品饰品；阁内压制 realm7，出阁还原龙宫 realm6）；**寒墨行宫（旧魔宫）**（W5 增补 2026-08-20，北俱芦洲北方海域·北海海底秘境，入口 x=4950 `[↑] 进入寒墨行宫`：弱水走廊 NoFlyZone 禁飞踏礁行，墨鲛×2 巡游+寒渊龟×2 厚甲成列+精英·噬灵墨鲛守殿，**寒渊君** Boss realm9 HP1250（250×5）必掉命名表 han_mo_gong **玄冥归元丹 xuan_ming_dan+玄冰髓**，宫心高台隐藏秘藏极品灵石×1，宫内压制 realm9）；各配 test_gu_jian_zhong/da_yan_ta/di_xin_huo_ku/huang_gu_bing_mu/da_lei_yin_si/cang_zhen_ge/han_mo_gong.gd 端到端测试
- **`Portal`** (`src/nodes/portal.h/cpp`) — Self-contained room transition (composition over inheritance)；门口交互用 **↑（上键）**进入/离开房间，提示 `[↑] 进入/离开`，X 已从门口交互移除（Portal `_process` 只轮询 `up`）
- **`CameraRoom2D`** (`src/nodes/camera_room_2d.h/cpp`) — 跟随增益随距离缩放（高速飞行不落后）+ room lock
- **`CultivationSystem`** (`src/cultivation/`) — 13 境界、int64 累计修为经验（9系门槛，**到顶封顶卡境界**）、期数、四轴（门派/五仙/出身/果位）、混元一气、TitleComposer 称号、灵力法力池（与修为分离，自动回复）、生命/攻防速随境界、突破调试开关。**数值平衡（session 011）**：修为门槛金丹起 ~3.3×/境（非×10，打怪路线可持续）、击杀修为随境界 `15×(1+realm)`、顶端金仙/天尊攻防平滑（42/38→32/30，100/100→60/50）。**仙元体系（session 014）**：飞升入真仙 `_set_realm_internal` 凡尘修为清零(`_lingqi=0`)+仙元从0重起（九九归一，渡劫后灵力清零转仙元）；9 系门槛 真仙 99,999/金仙 **999,999**（大圆满=金仙经验满期数、混元走 `attain_hunyuan()` 特殊解锁非经验堆出）；`_xianyuan`/`is_immortal`/`get_mana_name()`（灵力→仙元）地基本已在，存档 `cd["xianyuan"]`；**HUD 修为条真仙+ 改显「仙元 N%」**（前缀随境界切换，`_on_language_changed` 按当前境界重取防错显）。**元婴分叉（session 019）**：肉身成圣/元神修炼双轨经验（`feed_path(0/1)`，100/级共5级，元婴起）——近战系行为（武技/近战击杀/受击）养肉身→物攻+防御生命+3%/级+三灾减伤8%/级，法术系行为（法术/投射物击杀）养元神→法强灵力+3%/级+法则回复+5%/级；合体「形神合一」弱侧补80%差值汇合后双轨同步；focus 称号轴自动跟随高侧；存档 `cd["path_body"/"path_spirit"/"path_merged"]`；功法页分叉分区
- **`AbilityManager`** (`src/cultivation/`) — 境界门控能力（纳戒/飞行/云游等）；**定义表已外抽 `data/abilities.json`**（22 条：15 主动+7 被动，ensure_loaded JSON 优先+硬编码兜底，能力页渲染接表）
- **`BreakthroughManager`** (`src/cultivation/`) — 机缘突破唯一入口：L 打坐（修为封顶自动请求）→ SignalBus `breakthrough_requested` → 叙事事件×6 / 心魔劫·三尸劫（战斗秘境，属性随玩家缩放，**镜像 realm=玩家同境**——威压/灵压不可慑服劫数，Enemy `no_drops`）/ 三灾连考；秘境复用 Portal 模式（场景加载+玩家重挂载+相机锁定）；失败境界不变、经验保持封顶可重试。**波次计数归零修复（session 022）**：`_enemies_alive/_waves_left/_wave_check_pending` 在 `_start_event` 与 `_finish` 双路归零——此前玩家战死心魔劫/三尸劫后存活劫敌随 arena 释放但计数不递减，重试时 `_wave_check` 永远早退、事件管理器永久卡死（test_breakthrough 为确定性回归测试）
- **`TribulationController`** (`src/cultivation/`) — **渡劫 v2（session 019）：三灾齐至 + 天罚使 Boss**。雷/火/风全程并发（不再分阶段连考）：雷灾（落雷 2.2s 间隔/1s 预警，Boss 半血激怒→1.4s；**三灾/雷域全组参数入 `data/tuning.json` tribulation 段**）/阴火（1s tick 常压 DoT）/赑风（罡风推移+风蚀+**控制反转按阵风周期重掷**）；**天罚使**（劫云化身 Boss，雷法远程 HP2500，realm 镜像玩家，no_drops，斩之即渡劫成——`boss_died` → `tribulation_finished(true)`；**已升级为正式多阶段 Boss（session 022）**：enemy_id `tian_fa_shi` 入 enemies.json，三阶段——雷球直射/雷链扇形弹/雷域落雷圈，潜伏开火 bug 同修；**Enemy 自身 `boss_died` 信号此前只声明从未 emit，已修**——SignalBus 版之外补发自身版，天界巨灵神 connect 同步生效）；**三灾伤害全走 `take_damage_typed(DMG_ELEMENTAL, ELEM_LEI/HUO/FENG)`**（元素抗性可减免，物理防御不可——渡劫非堆防硬抗）；渡劫过渡态 DU_JIE（失败战死→退回大乘+天罚使清场+效果还原）；**双过法联动元婴分叉**：肉身等级→三灾减伤 8%/级（硬抗道，L5=40%），元神等级→雷预警+15%/级+风反转概率-18%/级+阴火辅减免 6%/级（躲避道）
- **`Inventory` / `ItemDatabase` / `ItemPickup`** (`src/inventory/`, `src/nodes/`) — 24→999 纳戒扩容、装备三槽、掉落拾取
- **`SaveSystem` / `GameManager`** (`src/core/`) — ConfigFile 存档、检查点、重生、击杀统计
- **`GameHUD` / `TelemetryPanel` / `InventoryPanel`** (`src/nodes/`) — UI 三类分立：游戏 HUD（生命/灵力/修为%条，F4）/ 遥测（F3/F5）/ 背包（ESC 菜单首页，无独立键）。**背包类型筛选**：物品标题行右侧筛选行（[全部] 消耗品 材料 装备 关键物品，[活动项] 括起），网格顶行再按 ↑ 进筛选行，←/→ 循环切类型（网格按类型过滤，`_filter_matches`），↓/X 返回网格筛选保持；重开背包回「全部」；GameMenu 背包页驱动 `ext_navigate/ext_navigate_h/ext_use`。**选中项说明行**：网格下方 ItemDesc 单行显示物品 desc（效果数值/来源/可种时长，全部 31 物品均有说明；网格 6 行窗口）。**灵石余额**：网格下方右侧 CurrencyLabel 四阶显示（下/中/上/极，`currency_changed` 实时刷新）。**多 Boss 血条**：顶部居中，`boss_fight_update(name,cur,max)` 按名惰性建条、`boss_fight_ended(name)` 按名移除——黑白无常同场两条、**任意数量动态增删**（deque<BossBarUi> 元素地址稳定），自上而下紧凑排列，**每条一个独立 Control 控件**（内部 bg/fill/名字，名字垂直水平居中写进条内，不占额外行），F4 隐藏按各条 alive 恢复，玩家阵亡全撤；**名字后缀修为境界**（「赤瞳魔狼 · 筑基」，建条时按名在 enemies 组找实体读 realm 缓存 realm_tag，realm≤0 不显；`get_boss_bar_name()` 仍返回纯名字，boss_dead flag 不受影响）
- **`GridList`** (`src/nodes/grid_list.*`, nodes.cppm 导出 + GDREGISTER) — 统一格子列表组件：数据 = `Array of Dictionary {text, color?, dim?}`，host 驱动交互（`move_selection/get_selected`），cell 池（frame+bg+Label 11px），行数按 size.y 推导尺寸变化自动重建；`set_active(false)`=只读无选中高亮（被动/锁定项灰显）。**2D 网格导航** `move_selection(dx,dy)`：横向（dx）行内钳制不跨行回卷、末行不满退行末；纵向（dy）±列数。已接入背包物品、仓库双栏、技能页主动/被动、能力页、法宝页、炼丹页——物品/技能/法宝/丹方统一格子呈现；**物品条目 `item_id` 自动显示 16×16 图标**（背包/仓库/商店），其他条目仍用文字
- **DamageNumbers** (`src/nodes/`) — 伤害数字唯一入口：SignalBus `damage_dealt(pos,amount,is_player_victim)` → 世界坐标上浮淡出（敌=金/玩家=红）
- **DamageCalculator** (`src/combat/combat.cppm` 内联，原 `damage_calculator.h` 已并入 combat 模块接口) — 伤害统一结算：物理(防御减免,min1)/法术(抗性比例,cap0.9)/元素(五行抗性,克制×1.25只增伤)；`DamageInfo`+`DefenseProfile`；HitBox/Projectile 携带 `damage_category`+`element`，投射物经 `take_damage_typed` 入口
- **GongfaSystem** (`src/cultivation/gongfa_system.*`) — 功法：炼体/练气双槽(1+1)，**品级四阶 黄/玄/地/天（层数精简 3/4/5/6，老档 clamp；session 020）**——天品×2（龙象功炼体/太清经练气）大乘 realm 8 自动领悟换装；行为喂养主系100%/副系20%(受击/近战击杀养炼体，耗灵养练气)，层数乘区(1+每层×层数)，切换保留熟练(_known)，存档 pd["gongfa"]；**飞升仙化**：realm_changed 到真仙(≥10)→_known 全部功法每层效果×1.5 晋升仙品（幂等+存档 xian_promoted+新学立即仙化+老档 _check_current_realm 兜底）；**大品天仙诀** da_pin_tian_xian_jue=先天仙品(grade 4，数值即仙品档不吃×1.5，常规 `equip_gongfa` 对未习得的先天仙品拒绝)；**获得线已接通（W5-1，2026-08-20）——斜月三星洞·菩提传法**：洞内菩提祖师 NarrativeNode（once_flag `da_pin_tian_xian_jue_learned`，precheck `check_puti_acquisition` **金仙（realm 11）门槛**，不足单行拒绝叙事；once 后再交互播 after_lines）→ gm_method `grant_da_pin_tian_xian_jue`（game_manager.cpp:813）→ **`GongfaSystem::grant_gongfa` 先天仙品专用通道**（不经 equip 拒装门槛，直接入 _known 并装上练气槽，幂等——重复调用返回 false）；习得后 equip 允许重新装配（切换保留熟练）；test_gongfa_acquisition.gd 端到端（门槛拒绝/传法习得装备/幂等/效果乘区/存档往返）
- **SkillSystem** (`src/combat/skill_system.*`) — 武技/法术/神通/仙法/被动统一 Skill 管线：**12槽**(QWERTY上行0..5 + ASDFGH下行6..11；`slot_type()` 分组门控 Q/W/A/S武技 E/R/D/F法术 T/Y/G神通 H仙法)，武技=物理+冷却驱动(凡人起步破空斩/突进斩装A/S)，法术=元素伤害+耗灵+冷却(炼气授予火弹/冰锥装D/F)，神通=耗法则之力(化神授予缩地成寸装T,FX_BLINK碰撞安全瞬移)，仙法(真仙授予天雷引装H)；存档 pd["skills"]（**旧 8 槽档经 OLD8_TO_NEW 索引迁移**：A/S/D/F 0..3→6..9、T/Y 6/7→4/5、G/H 弃）
  - 主动 13 个：武技×4(+旋风斩AOE/升龙击上跃，炼气) 法术×5(+雷咒雷元素/土盾自buff，筑基；御剑术3发剑扇，金丹) 神通×3(+金刚不坏2.5s无敌/三昧真火，化神) 仙法×1(天雷引，真仙)；FX 9 种(MELEE_SWING/LUNGE/PROJECTILE/BLINK/AOE_SWING/RISING/SELF_BUFF/PROJ_FAN/INVULN)；**连招表已外抽 `data/combos.json`（session 023）**——4 条定向 prev→next 倍率/窗口/话术，JSON 覆盖 COMBO_DEFS 兜底；skills.json combo_* 字段退役死数据
  - 被动 TYPE_PASSIVE×6（学会即常驻不占槽，乘区添头）：神行百变(炼气,速12%)/剑心通明(筑基,攻10%)/铁布衫(金丹,防15%)/灵台清明(金丹,回灵25%)/风雷双翼(元婴,飞速15%)/道法自然(化神,法则回复25%)；挂钩 攻→get_effective_attack / 防→take_damage / 速→_update_move_speed / 飞速→FlyState / 回灵→mana_regen_mult(功法×被动) / 法则→_law_regen_mult
  - 雷元素 ELEM_LEI：不入五行克制环；**敌人投射物 `proj_element` 字段数据驱动**（enemies.json，雷兽/天罚使/珠母精等弹体走对应元素结算吃抗性，雷弹紫电染色 Color(0.65,0.45,1.0)）
- **五区地图** (scenes/main.tscn + scripts/bootstrap.gd) — 落霞村外围(0~1300)/青竹林(1300~2600 单向竹台跳跃)/断崖绝壁(2600~3900 墙跳烟囱)/幽谷(3900~5200 飞行沟壑3900~4400，谷底y=420)/谷深处(5200~6000 BOSS+悟道崖飞行高台y=90)；检查点×4(1320/2820/4450/5250)；新敌人 竹妖/崖枭/崖弓/谷枭/雷兽/幽谷螭龙(BOSS 300血)；草药全闭环(悟道茶×2/冰心莲/赤焰花/金刚藤摆点)
- **四大部洲** (design/world-map.md，后西游设定) — **ContinentManager** (`src/core/continent_manager.*`)：洲定义表（东胜神洲main.tscn/西牛贺洲金丹/南赡部洲炼虚/北俱芦洲渡劫），`get_continent_list/can_travel/travel_to`；洲=根场景整景切换，**旅行桥**（GameManager 函数局部 static 收集存档→新场景 GameManager 应用，全恢复+落点；**严禁文件级 static Dictionary**——引擎内存初始化前构造必 segfault）；跨洲读档走同一桥；**WorldCommon** (`scripts/world_common.gd`，preload 无 class_name——CLI 全局缓存不可靠） 承载公共装配，各洲脚本只搭地形内容；HUD 洲名横幅（continent_changed→2.8s 淡入淡出，仅踏上洲土播报）
- **云海强渡** (scenes/continents/yunhai.tscn) — `travel_to`=先渡云海（检查点改写起云台，`cp["travel_dest"]`记目的洲**随档持久化**，GameManager `_travel_dest` 成员随 checkpoint 段存取）；`travel_to_direct`=直达（调试）；登岸区→`complete_travel`（到岸清 dest）；云海机制：无地面云墩+罡风带（**位移直推**——速度增量被状态机每帧覆写）+落雷柱（预警1s→劈落0.25s）+坠海遣返（y>420 回起云台+15%代价）+雷鸟；过渡场景 `_ready` 保持上一洲身份不播报

- **城镇安全区 + 过渡区** (2026-08-29；过渡区 2026-11-26) — **SafeZone** (`src/nodes/safe_zone.*`，Area2D)：区内敌人失去视野（`Enemy::can_see_player` 抑制——玩家或自身在区内均不索敌，chase 自然退回 idle/patrol）+ 玩家缓速休整（HP 1%/s + 灵力额外 ×1，`Player::_physics_process`）；查询走 `"safe_zones"` 组静态遍历 `SafeZone::is_point_safe(point)`（无共享状态，跨场景自然生效）；进出经 interaction_prompt 提示。**仅世界层生效**——Portal 房间/洞天挂洲原点（内容带 0..~700 坐标重叠），enemy/player 两侧都有 `get_parent()==current_scene` 守卫，房间内一律不抑制不休整。**TownNpc** (`src/nodes/town_npc.*`，Area2D，ShopKeeper 交互模板)：贴近 `[X] 交谈/歇息`；交谈型头顶气泡 2.5s 循环播放台词；歇息型（heal）X=HP/灵力全恢复；`"town_npcs"` 组。**WC.create_town(root, x, half_w, town_name, npcs, ground_y)**：**TownTransitionZone 外框（左右各+120px/高180，含内圈）+ SafeZone 内圈 + 像素村舍×2（缺素材回退多边形）+ 名牌 + NPC**；过渡带只铺道路/树木/灯柱，两个 spawn 入口拒绝刷怪，玩家入圈即脱战、误入敌人自然退出且无休整，Portal/洞天按父节点豁免（npcs=[{name,color,lines,heal,dx}]）。**落位硬约束：城镇须 x>700**（全部房间挂洲原点 0..~700，地心火窟最远 698；且 Area2D 插入原点带会扰动房间内 zone 事件顺序——冰墓测试踩过）。五洲城镇：东胜·落霞村(700)/西牛·避火庄(1700)/南赡·长安坊市(1450，与 ShopKeeper 同城)/北俱·苦寒驿(2500)/天界·天庭街市(1400)；test_towns.gd 覆盖过渡区边界/双入口禁刷/追击脱战/误入退出/无回复/素材与五州装配

- **云游阵** (2026-08-29，快速传送) — **TeleportArray** (`src/nodes/teleport_array.*`，Area2D)：
  各地阵碑（石碑+云纹，已铭刻青光/未铭刻暗沉），走近**自动铭刻**（GameManager flag `tp:<id>`，随档持久随旅行桥携带），
  贴近 `[X] 驾云` 开 **TeleportPanel** (`scripts/teleport_panel.gd`，GDScript，CanvasLayer 115，
  PillLabPanel 模式——GameMenu/DongtianManager 有同名防抢守卫)：列出 data/teleports.json 全部阵点，
  未铭刻显「？？？ · 未铭刻的阵点」不可选，↑/↓ 选阵 X 驾云 ESC 关（打开暂停）。
  同洲落阵点坐标直达；跨洲走 `ContinentManager::travel_to_direct_to(id,x,y)`（存档桥+自定义落点，
  境界门控同云游：金丹/炼虚/渡劫/真仙，不足灰显 gate 话术拒行）。
  定义 `data/teleports.json`（10 阵点：每洲城镇+花果山/东海之滨/流沙河西岸/五庄观/南天门），
  DataLoader `get_all_teleports`（数组序=面板序），**WC.setup 自动生成本洲阵碑**（setup_teleports，
  无需各洲脚本改动）。阵碑面板同帧双消费守卫：open_panel 记 `Engine.get_process_frames()`，
  开帧的 interact 不再当「驾云」。test_teleports.gd 28 断言
- **东胜神洲补完** — 花果山(6000~8000：桃林粉台+猿怪+仙桃)+水帘洞秘境(scenes/rooms/shuilian_dong.tscn + scripts/rooms/，Portal 房间模式，白猿老祖精英，秘藏**身外化身残卷**)+东海之滨(8000~9000：巡海夜叉精英远程+**定海神针铁**武器攻+25 地品)；世界尽头墙移至 9000；检查点 6200/8200；**东海龙宫秘境** (scenes/rooms/longgong.tscn + scripts/rooms/longgong.gd，x=8600 入口 `[↑] 入东海龙宫`，Portal 房间模式)：深蓝海底+光柱+珊瑚柱+海底台，**弱水走廊 NoFlyZone 禁飞**，虾兵×2(HP200 realm5)/蟹将精英(HP450 realm6)/**镇守将** Boss(is_boss 后 max_health 800 realm7)；秘藏 **避水珠 bi_shui_zhu**(饰品槽 **水抗20%**——配套弱水禁飞的海底生存装)/**千年珍珠 qian_nian_zhen_zhu**(修为+2000+回灵，低能量自动服用)/灵石；**龙宫藏珍阁二层**（宫内 x=438 `[↑] 入藏珍阁`，详见秘境副本×7 条）
- **装备元素抗性管线** — Item 加 `float elem_resist[8]`（JSON `elem_resist` 数组 + fallback 兜底）；`Player::_take_damage_typed` 汇总**装备**元素抗性进结算（与 buff/被动/技能抗性同乘区）。抗性饰品：避水珠（ELEM_SHUI 0.2）/离火珠（火 0.2）/**雷纹佩 lei_wen_pei**（ELEM_LEI 0.2 地品，天界飞檐秘藏）/**定海珠 ding_hai_zhu**（ELEM_SHUI 0.25 天品，藏珍阁 Boss 必掉）
- **秘籍物品管线** — Item 新字段 `learn_skill`：use_consumable 统一入口习得技能（数据驱动，残卷/秘籍通用）；新物品：仙桃(50%回血+300修为)/身外化身残卷(地品)/定海神针铁
- **身外化身·分身实体** (`src/nodes/clone_avatar.*` + Player `_summon_clone`) — TYPE_SHENTONG，FX_SELF_BUFF→`buff_shen_wai`(30s 攻+35%) **之外再召唤 CloneAvatar 实体协同作战 30s**：属性快照（HP×50%/攻×60%/速×80%），索敌 enemies 组 300px→贴身近战（HitBox layer5/mask4 重扫），无目标跟随玩家，**与玩家互加碰撞例外**（`add_collision_exception_with`——所有 body 默认漏带 layer 1 位，不分身会被玩家身体挡住），可被击杀（HurtBox layer3/mask6），击杀修为经 `gain_spiritual_energy` 转发本体，**至多同时 2 个**（第 3 次施放顶掉最老）；化神可施(法则50/冷却60s)，**非境界授予**，水帘洞残卷习得
- **GameMenu 云游页（云游图 v2，2026-08-29）** — 第7页「云游」：**可视化世界地图**——五节点按地理方位落位（东胜居东/西牛居西/南赡居南/北俱居北/天界浮空顶部），有机 10 边形岛体（固定抖动表）+ 岛影 + 选中金环（外）/当前绿环（内）双层描边；云海航线点线四洲环渡 + 北俱→天界登天虚线；海底板 + 天界云带；锁定洲灰岛体 + 洲名暗底垫（灰字可读）+ 岛下「条件：门槛」行；底部详情栏（选中洲名/描述/状态：当前所在洲·已解锁·境界门槛 + 操作提示）。**文本契约（test_travel.gd 依赖）**：标题「—— 云游图 ——」；节点名行含 ▶（选中）/【当前】/未解锁 字样；页内「未解锁」计数==锁定洲数（其他文案不得含此词）；「条件：」仅出自锁定节点附属行。↑↓←→ 循环选洲（列表序=min_realm 升序）X 前往（先关菜单还原暂停再 travel_to）；ContinentManager 在 _open_menu 惰性查找（WorldCommon 创建顺序在 GameMenu 之后）；未收录洲 id 兜底横排防越界
- **ArtifactSystem** (`src/cultivation/artifact_system.*`) — 法宝：槽0=本命(镜像Player本命,飞升后锁定)+次要×2(**飞升真仙 `unlock_secondary_slots()` 解锁 +3 → 共6槽**，存档 `secondary_unlocked`)，威力系数本命1.2~2.0/次要1.0→1.2→1.5(两段温养)，攻击型祭出复用Skill效果管线(耗灵+冷却)，辅助型常驻被动入防御乘区；法宝×6：飞剑(筑基)/照妖葫(金丹)/玄铁塔(元婴)/**八卦炉**(化神·辅助攻+15%)/**捆仙绳**(炼虚·攻击 FX_BLINK 索敌瞬身束缚一击)/**定风珠**(合体·辅助风抗+30%)（后三者境界突破赐残篇入包，X 使用经 `learn_artifact` 习得）；存档 pd["artifacts"]；**定义表已外抽 `data/artifacts.json`（session 023）**——7 法宝 JSON 优先+ARTIFACT_DEFS 兜底（FileAccess 直读仿 AffixDatabase，枚举名字符串映射，deque 字符串池）；不经过 DataLoader。**渡劫「只带本命法宝」**：`Player::enter/exit_tribulation` flag 置空式（装备攻/防/速/元素抗性豁免，不动背包数据，本命保留），BreakthroughManager 进 arena + 成败/战死双路恢复，HUD 渡劫中次要槽灰显。**法宝页可交互化**：GameMenu 法宝页 槽位总览(3×2 只读格) + 已拥有法宝**可选中 GridList**(↑/↓←/→) + **X 设本命**(觉醒后拒「本命已锁定」) + **A~H 装入对应槽** + 详情行；此前为纯只读展示页，本命从未有 UI 入口
- **B键切页**: `Player._skill_page` + `skill_page_changed` 信号；法宝页 A~H=法宝槽0..5(T/Y两页通用)；页机制通用可扩技能多页
- **法则之力** (CultivationSystem) — 化神解锁独立能量条(max100,回复3/s+击杀+10)，神通唯一消耗源；HUD 底部居中紫条（修为条上方，化神解锁才显示，隐藏时下方元素上移补位——`_layout_left_column` 动态堆叠）；存档 cd["law_power"]
- **SectSystem** (`src/cultivation/sect_system.*`) — 宗门：四宗一散（蜀山攻/昆仑灵力回灵/蓬莱生命防御/魔罗击杀修为+攻），职位 外门(0)/内门(100)/真传(300) 加成随档升；贡献=击杀+1/Boss+10；炼气门槛拜师、叛门贡献清零、已学专属技保留；乘区全走既有组合点（攻/生命/灵力上限+回灵/防御/击杀修为）；专属技×4（万剑归宗金系剑扇/太清神光水系法术/玄龟护体自buff防25%/血影斩突进）；存档 pd["sect"]
- **威压/灵压** (`src/nodes/player.*` + `enemy.*`) — 威压 U：耗灵30/cd8s/r240px（**参数已入 `data/tuning.json` aura 段，session 024**），realm<玩家→慑服(suppress:定身+灰显 2+0.5×gap s cap5)；灵压 I：耗灵45/cd15s/r200px，realm≤玩家-2→法伤 atk×(2+0.5×gap)，gap≥4→镇杀99999；护佑：敌方高阶(realm≥玩家)在场→300px低阶全免+反弹5%(U)/8%(I)生命；Enemy新增 realm 字段+suppress(t)+enemies group；bootstrap 全敌 realm 标注（0小怪→4螭龙→8北俱）
- **地府/生死簿/勾魂** (`design/cultivation-realms.md` §五) — **SoulLedgerSystem** (`src/core/soul_ledger_system.*`) 独立生死簿：簿上寿元=物种默认100 ≠ 实际寿元(**寿元表已并入 `data/realms.json` 每境 `lifespan` 字段，session 023**——SoulLedgerSystem 直读+硬编码 TABLE 兜底，天尊=∞ 判定留码；随境界 凡人100/炼气150/筑基250/金丹500/元婴2000/化神5000/炼虚8000/合体12000/大乘20000/渡劫50000/真仙100000/金仙200000，**天尊（三清级）跳出五行寿元无限 ∞**——个人信息页显「寿 簿上/∞」金，且天尊不再被勾魂)，信息差=勾魂错抓；出身/原身/**划名标记**：`_soul_protection`(免死一次)+`_struck`(永久阴寿豁免——划名后不再被勾魂，勾魂错抓的终点)，存档 pd["soul_ledger"]；个人信息页寿元「寿 簿上/实际」（实际>簿上绿）+ SignalBus `lifespan_changed/soul_protection_changed/ledger_inspect_requested`。**勾魂使**：濒死(HP<20%)刷黑/白无常（Enemy `is_soul_reaper`+no_drops，realm≥玩家），反杀+30修为、被击杀→魂魄入地府。**死亡三分支** (`GameManager::on_player_died`)：免死(划名→原地满血复活，最高优先)/勾魂使击杀→入地府/正常→回检查点；地府内死亡→还阳。**地府场景** `scenes/continents/difu.tscn`（全场景切换，`enter_difu/huan_yang` 走 change_scene_to_file+旅行桥，**不走 request_scene_change** 防污染 `_respawn_scene`）：判官(mode=查簿, HUD overlay 显出身/原身/寿元/划名状态)+**秦广王(mode=审判，一殿初审核对生死簿叙事)**+生死簿(mode=改簿划名→免死+阴寿豁免)+还阳出口；入口在南赡部洲长安 `SceneGate`(scripts/gates/, ↑ 触发 gm_method)；互斥：地府内不再刷无常、子空间/机缘中不刷
- **灵石货币（四阶通用钱包）** (`src/core/currency_system.*`) — 灵石独立成钱包不占背包：下品/中品/上品/极品 四档，每档 ×10 价值（1极=10上=100中=1000下），价格一律下品基准；`add/spend(自动破零+找零高档回填)/can_afford/get_total/exchange(from,qty,to 保值兑换)`；存档 data["currency"]+老档迁移（inventory spirit_stone→钱包下品）；拾取路由 Item 新字段 `currency_tier`（-1普通/0..3档位，拾取直入钱包）；SignalBus `currency_changed`；物品 `spirit_stone`(下品)/`spirit_stone_mid/high/peak`
- **商店系统** (`src/core/shop_system.*` + `src/nodes/shop_panel.*`/`shop_keeper.*`) — 长安坊市灵石买卖：Item 新字段 `buy_price/sell_price`(0=不可买卖，JSON+fallback)；**ShopSystem** buy(扣钱包+入库,不足拒)/sell(扣物品+回钱包下品,货币/关键物不可卖)/get_stock(**货架清单已外抽 `data/shops.json`，session 023**——顶层 shops 字典预留多店、默认店 chang_an，硬编码 STOCK 兜底，价格仍走 items.json)；**ShopPanel**(CanvasLayer 116，三栏 GridList 商店货架|玩家背包|灵石兑换，Q/E 切栏循环，X 购买/卖出/兑换，顶部四阶余额，打开暂停)；**ShopKeeper**(Area2D, StorageChest 模板, "[X] 交易")；人参果(五庄观镇观灵果, 80%回血+800修为+饱食+攻防15% 900s)
- **南赡部洲** (`scenes/continents/nanzhanbu.tscn` + `scripts/continents/nanzhanbu.gd`，炼虚门槛走云海) — 长安坊市(商店掌柜)+五庄观(人参果/灵石拾取)+**地府入口正式版**(长安城内 DifuGate，花果山旧入口已移除)
- **西牛贺洲** (`scenes/continents/xiniuhe.tscn` + `scripts/continents/xiniuhe.gd`，金丹门槛) — 三段：**火焰山**(赤岩台地 + **环境火伤** FireZone 岩浆池 + 火鸦/火牛 + **芭蕉扇**铁扇公主遗物)、**灵台方寸山**(高台 + **斜月三星洞秘境** rooms/xieyue_sanxing_dong 菩提道统)、**流沙河**(**弱水 NoFlyZone** 禁飞须跳石墩 + 沙怪)。机制：**FireZone** (`scripts/zones/fire_zone.gd`，Area2D dot 扣血，`extinguish()` 可灭，组 `fire_zones`)；**NoFlyZone** (`scripts/zones/no_fly_zone.gd`，置 Player `_flight_blocked` → `can_fly()` false + FlyState 进入即坠)；**芭蕉扇**(法宝 FX_PROJ_FAN 风刃，祭出时扇灭环境火开道，Item `learn_artifact` 字段=使用得法宝)；**菩提心法**(新被动 PAS_ELEM_RESIST 全元素抗性+10%，挂 Player 元素抗性计算，三星洞残卷习得)
- **北俱芦洲** (`scenes/continents/beijulu.tscn` + `scripts/continents/beijulu.gd`，渡劫门槛 realm 9，最后一洲) — 四段（W5 补北方海域）：**极北冰原**(**冰面打滑** IceZone：Player `_slippery` → Idle 摩擦骤减 + Run 渐进加速，惯性滑冰)、**玄冰高原**(**极寒 ColdZone**：Player `_chilled` 减速30% + 冰伤 dot，DMG_ELEMENTAL+ELEM_SHUI 冰心丹可减免；**玄冰窟秘境** rooms/xuanbing_ku 上古巨兽巢穴遗迹，龙骨/玄冰参秘藏)、**上古荒原**(**上古巨兽·玄冥** Boss realm10 守关 → **炼体圣地** RefineSpot X 交互 炼体 buff → **南天门序章** 天界之门地标)、**北方海域**(4300~5100 北海之滨，**寒墨行宫**入口 x=4950，南天门之后飞升往还地)。机制：**IceZone** (`scripts/zones/ice_zone.gd`，Area2D 置 `slippery`)；**ColdZone** (`scripts/zones/cold_zone.gd`，置 `chilled` + dot)；**RefineSpot** (`scripts/spots/refine_spot.gd`，StorageChest 模板，X 炼体)。新物品：龙骨 long_gu(材料)/玄冰参 xuan_bing_shen(草药可种)/玄龙丹 xuan_long_dan(渡劫丹方：攻防+20% 900s)；BuffSystem 加 buff_lianti(防20% 600s)/buff_xuan_long(攻防20% 900s)
- **天界** (`scenes/continents/tianjie.tscn` + `scripts/continents/tianjie.gd` + `scripts/gates/tianjie_gate.gd`，真仙门槛 realm 10，**南天门登天**) — 北俱芦洲上古荒原「南天门序章」地标处 ↑ 触发 `travel_to_direct("tianjie")`（真仙腾云直达，**不渡云海**——云海是金丹门控的凡俗强渡；realm<10 拒行「天威浩荡，真仙方可登天」，SceneGate 交互模板）。三段：**南天门外**(云海石阶 + 天兵×2 + 增长天将精英远程)、**天庭街市/凌霄殿外**(琼楼高台 + 天将×2 + 飞檐隐藏秘藏上品灵石×2)、**兜率宫+蟠桃园**(老君丹炉 + 遗丹玄龙丹 + 桃树/蟠桃拾取×2 + **巨灵神** Boss realm11 金仙级 HP4000 守关，Boss 身后蟠桃+极品灵石赏格)。检查点 200/1700/2750；新物品 **pan_tao 蟠桃**；data/continents.json 注册（真仙门槛）。**凌霄宝殿**（飞升结局，rooms/lingxiao_dian.tscn + scripts/rooms/lingxiao_dian.gd）：巨灵神身后**条件门 CondPortal**（`scripts/gates/cond_portal.gd`，flag `boss_dead:巨灵神` 满足 ↑ 触发内部 Portal 房间模式，否则拒绝提示 2.5s——Portal 子节点 monitoring 关掉由门统一门控手动 trigger）；殿内**太白金星**（引见叙事 once_flag yudi_intro → after_lines 指引）+**玉皇大帝**（混元仪式=飞升结局：precheck `check_hunyuan_ready`（金仙大圆满+boss_dead:巨灵神，不足则单行拒绝叙事）→ 7 行仪式叙事 → `complete_ascension_ending`：attain_hunyuan + ending_seen flag + 全恢复，once_flag ending_seen → 后日谈 after_lines）
- **持久化 flags + 通用叙事节点**（session 017，飞升结局地基）— GameManager `set_flag/get_flag/has_flag`（`_flags` Dictionary，存档 `data["flags"]` 段，旅行桥 collect/apply 自动携带）；**`boss_fight_ended(name)` 自动落 `boss_dead:<名字>` flag**（GameManager::_on_boss_fight_ended，Boss 守关门控通用，黑白无常等勾魂使也记但无碍）。**NarrativeNode**（`src/nodes/narrative_node.*`，GDREGISTER）通用叙事交互节点：Area2D + interaction_prompt + X 轮询（StorageChest 模板），X 开 overlay（CanvasLayer 121，暂停世界+逐行推进，PROCESS_MODE_ALWAYS 但树暂停时（非自身 overlay）不响应交互——防 GameMenu 暂停期误触）；属性全 set() 装配：title/lines/prompt/color/precheck_method（gm 方法返回 String 非空=单行拒绝叙事）/gm_method（首轮走完回调）/once_flag（首轮完成落档）/after_lines（once 后再交互播放，不再 precheck/回调）。test_lingxiao.gd（34 步端到端：flags/真杀巨灵神落 flag/条件门拒入与放行/太白 once+after/玉帝拒绝+仪式全流程 hunyuan+ending_seen+全恢复/flags 随档/出门）
- **ContinentManager JSON 接线** (`src/core/continent_manager.cpp`) — 洲定义表已接 `data/continents.json`（JSON 优先 + `CONTINENT_DEFS` 硬编码兜底），云游页按 min_realm 升序；const char* 生命期用 `std::deque<std::string>` 静态池承接（vector 重分配会悬垂 SSO 缓冲）
- **任务系统（2026-11-20）** — **QuestSystem** (`src/core/quest_system.*`，GameManager 持有，`get_quests()`)+ `data/quests.json`（JSON 数组+硬编码双任务兜底）：未接取/进行中/可交付/已完成四态；击杀目标读 `enemy_killed` 的 enemy_id，采集目标与背包实际数量双向同步（用掉任务物会退回进行中）；NPC 复用 **NarrativeNode `quest_id`**，按状态选 offer/active/ready/done 对话，对话结束统一 `advance_quest` 接取或交付，头顶 !=可接/?=可交付；奖励支持修为/下品灵石/物品，完成态幂等，背包不足时回滚本轮物品且不发其他奖励、不扣采集物；存档独立 `data["quests"]`，读档与跨洲旅行桥共用恢复。落霞村实装「村外除患」（山魈×1）与「采集止血草」（×3、交付消耗）；GameMenu 新增任务页（2 列 GridList+目标/发布人/奖励详情），现共 12 页，图鉴仍为末页；`test_quest_system.gd` 29 断言覆盖真实 NPC、双目标、满背包回滚、幂等、存读档和真实跨场景恢复
- **GameMenu** (`src/nodes/game_menu.*`) — ESC 多页管理菜单（个人信息/背包/能力/功法/技能/法宝/宗门/云游/熔炼炉/任务/设置/图鉴 共12页），**个人信息页**=人物数据总览（境界/生命/灵力/攻击`get_effective_attack`/防御`get_effective_defense`/速度/饱食/寿元，寿元走 GameManager→SoulLedgerSystem）；托管 InventoryPanel（外部驱动 ext_navigate/ext_navigate_h/ext_use）；背包页=GridList 2D 导航（↑/↓ 行移 ←/→ 列移，顶行↑进类型筛选行）+ 筛选；能力页=主动/被动分区技能树总览（只读 v1）；技能页=主动装配（↑/↓←/→ 选已学主动，A/S/D/F/T/Y 装入对应槽，类型不符拒装提示）+被动分区（名+效果%）；宗门页=未入门四宗列表选宗拜入/已入门职位贡献加成总览+叛门；设置页 8 行：主音量/语言/**窗口模式**(窗口/无边框全屏/独占全屏 3 档——Godot 4 FULLSCREEN 即无边框全屏)/**分辨率**/**帧率**(60 起、上限档按系统最高刷新率动态生成+无限，默认=系统最高刷新率，`Engine.set_max_fps`)/**垂直同步**(关/开，`window_set_vsync_mode`)/保存/退出。**显示终案 v2（session 019 用户定案）**：和普通游戏一样——**分辨率行=原生分辨率档**（1280×720/1600×900/1920×1080/2560×1440/3120×2080/3840×2160，cfg `res_idx` 持久化，默认 1920×1080），常规语义：**全窗口模式可调**——窗口/无边框全屏=窗口尺寸（`window_set_size`）、独占全屏=显示模式（影响渲染精度）；**内部渲染比例固定 16:9（content_scale_size 480×270）**，非 16:9（16:10/3:2/4:3/21:9）由 `aspect="keep"` 居中黑边兼容——不自动匹配比例、不延伸视野（`_sync_auto_aspect`/ASPECT_PRESETS 那套已删）；窗口大小用户自管一概不碰（无窗口大小行/无几何纠偏代码），缩放固定分数倍（fractional，窗口/全屏填满无黑边，非 16:9 仍黑边）；**启动首帧 `_process` 再 `_apply_display()`**（_ready 时窗口未完全就绪）；**HUD 渲染比例自适应**（session 018）：GameHUD `_sync_viewport()` 每帧比对 content_scale_size，变化即 `_relayout_hud()`——右锚（威压灵压 `_layout_right_side` x=vw-BAR_WIDTH-8）/底中（`_layout_left_column` 生命→灵力→[法则]→修为→饱食→境界 竖排自下而上堆叠于技能栏上方，寿元已移个人信息页）/底中（技能栏 `_layout_skill_bar` x0=(vw-130)/2, y=vh-48/24，节点顺序=创建顺序 4节点/槽）/左下（消耗品栏 `_layout_consumable_bar`，_skill_bar_nodes 下标 49 起）/全宽（洲名/交互提示/死亡遮罩/查簿 overlay 居中）/Boss 血条 x=(vw-240)/2；创建函数只管建节点，位置一律布局函数接管；持久化 user://settings.cfg [audio]+[display].window_mode/res_idx/max_fps/vsync（旧档 resolution_idx/custom_w/aspect_idx/scale_mode/fps_idx 随存档重写自动消失）；嵌套暂停安全（还原原暂停状态）；页签条独立 CanvasLayer 130；**翻页严格只用 Q/E**（`_input` 原始键码，←/→ 不被顶部翻页拦截，留给页内横向导航/筛选）
- **HUD 底部技能栏**: 12 槽两排紧凑居中（QWERTY 上行 y=222 / ASDFGH 下行 y=246，各 6 槽×20px），显示装配技能名首字+冷却秒数；B 切法宝页时下行 ASDFGH 显示法宝槽（上行 QWERTY 仍技能）；渡劫次要法宝灰显
- **BuffSystem** (`src/cultivation/buff_system.*`) — 丹药/食物/状态统一 Buff：**已真正接 `data/buffs.json`（session 022 修）**——`ensure_defs_loaded()` JSON 优先+硬编码兜底（此前 `find_def` 只扫硬编码，纯 JSON 条目如旃檀佛光静默失效）；Def `elem_all`=全元素抗性（对 1..ELEM_CAPACITY-1 生效，ELEM_NONE 除外）；同名刷新不叠加、到期自消、攻/防/元素抗性乘区钩子、HUD buff 行（名+秒）、存档 pd["buffs"]
- **AlchemySystem** (`src/cultivation/alchemy_system.*`) — 炼丹：丹炉随身，7 固定配方（**已接 DataLoader recipes.json**——JSON 优先 + 硬编码兜底，装入 `std::vector<Recipe>` 前**必须 reserve** 防 c_str 悬垂；`get_recipe_count/get_recipe/find_recipe/get_recipe_list` 全走 `ensure_loaded` 后的 s_recipes），**失败机制已实装（session 022）**：黄/玄品 100%、地品 80%、天品 70%（recipes.json `success_rate`，固定种子 xorshift32 判定 + `debug_set_next_roll` 测试钩子）；失败出 **丹渣 dan_zha**（售 1 下品）+ 材料损毁一半 + 喂练气+1，丹房面板/炼丹页显示成率；地品金丹门控，每炉喂练气+5；GameMenu 第8页「炼丹」**卡片化**（**熔炼炉三子页参数已外抽 `data/smithing.json`（session 024）**——装备铸造 5 方/法宝铸造 3 方/强化费用上限逐键覆盖+硬编码兜底；3 列 GridList：锁定=灰、材料够=绿、不够=红），**2D 导航** ↑/↓ 行移 ←/→ 列移（行内钳制不跨行回卷），X 炼制；详情行（y=170）显示 丹方名+效果（锁定附「（金丹起）」）+材料行（y=184）
- **品级五色（session 020）** — Item grade 全物品评定（0凡白/1灵蓝/2地紫/3天金/4仙青，封顶仙），统一 helper `grade_color()`/`grade_bg_color()`（inventory.cppm）；ItemPickup 非凡品本体染色+GradeBeam 光柱；背包/仓库/商店格子底色按品级淡染（GridList 条目 `bg_color`，选中金框优先）；蟠桃/人参果=仙品
- **草药** — 7 草药（MATERIAL）；**HerbNode** (`src/nodes/`) 采集点（[X] 采集入包+喂练气+2，枯萎，房间重进刷新）；小怪掉止血草/聚灵草，Boss 千年灵芝保底
- **use_consumable 统一入口** — Player::use_consumable(item_id)：扣数量+回血/比例回血/回灵(mana_amount)/修为(energy_amount)/buff；拾取自动用、背包面板、数字键栏全部走这里；聚气丹已迁移为回灵50。**丹毒机制（session 022）**：同种丹连磕递减（同种 buff 剩余>50% 再服本次药效 6 折）+ 60s 窗口内同种 ≥3 次积 **丹毒 buff_dan_du**（攻防-10% 120s，丹毒期同种丹再减半且刷新）——连磕丹药有代价
- **食物/辟谷** (`design/cultivation-realms.md` 饮食 L166-179) — **饱食度** `_fullness/_max_fullness`(Player)：凡人/炼气随时间衰减(0.3/s)，归零→`buff_hunger` 饥饿 debuff（攻防-20%，force-managed 吃食解除）；**食物倍率** 凡人1.0/炼气1.2；**筑基辟谷** `is_bigu()` 不再衰减+饱食度条隐藏+食物转纯 buff（不回饱食度）；HUD 饱食度条（底部居中竖排，境界标签其下）；信号 `fullness_changed/bigu_changed`；存档 pd["fullness"]；食物物品 糙米饭(full15+果腹防5%)/干粮(full25+干粮攻5%)/灵米(full40+饱足攻防8% 900s，**洞天可种 180s**，联动灵田)；来源=起始干粮×3 + 地图拾取 + 小怪掉落(25%/15%)；test_food.gd
- **数字键消耗品栏** — 1~6 快捷栏（consume_1..6），拾取消耗品自动入栏（首个空位/耗尽槽），HUD 技能栏上方一行（名首字+数量），存档 pd["consumable_bar"]
- **调试键**: F3 遥测 / F4 HUD / F5 突破无经验门槛开关 / F6 读档 / Q 突破
- **潜伏 bug 教训**: `Player::_on_enemy_killed` 通过 `connect("enemy_killed", Callable(this, "_on_enemy_killed"))` 连接，但从未 `ClassDB::bind_method` → Callable 解析失败静默无效 → 击杀喂功法/法宝温养/法则击杀回复全部静默失效（自实现以来一直无效，2026-07-25 修复）
- **DataLoader** (`src/core/data_loader.*`) — 启动时加载 `data/*.json` 到缓存，各系统 `ensure_loaded()` 惰性初始化，优先 JSON 不可用时退回硬编码。已接入：items/skills/buffs/gongfas/sects/drops/recipes/continents/events（BreakthroughManager 消费）/realms（`get_all_realms` 下标=境界序号 + `get_realm_tuning` 全局段：期数/混元/灵力回复率；CultivationSystem::ensure_defs_loaded 消费）/abilities（22 条能力定义，AbilityManager 消费）。状态总表见 design/data-externalization.md
- **DongtianManager** (`src/nodes/dongtian_manager.*`) — 洞天（design/dongtian.md）：炼虚解锁 `dongtian` 能力，安全状态按 **O** 进出随身小世界（scenes/rooms/dongtian.tscn，480×270 浮空灵地）；进出复用 Portal 模式（挂子场景+玩家重挂载+相机锁定），退出回到进入时位置；互斥检查：机缘事件（BreakthroughManager `is_active()`）/云海/Portal 房间（玩家父节点非主场景根）/战斗（enemies 组 chase/attack/boss_special），拒入经 interaction_prompt 给原因（2.5s 自消隐）；存档记返回点（洞天内坐标对外界无意义），读档 `force_exit_for_load()`；**入场景 `_suppress_player(-1)` 清除秘境压制残留（2026-11-26 补齐缺失方法）**；HUD 横幅复用洲名机制（SignalBus `dongtian_entered/exited`，退出时重播洲名）。**v2 灵田种植**：6 地块状态自持于 Manager（场景卸载不丢），现实时间生长（Unix 时间戳），空地 X 播种（背包品级最低可种草药）→ 生长倒计时 → 成熟 X 收获（种一收二+喂练气）；**FarmPlot** (`src/nodes/farm_plot.*`) 交互+视觉节点（scripts/rooms/dongtian.gd 运行时创建）；Item 新字段 `plantable`/`grow_seconds`（数据驱动，凡60s/灵180s/地600s）；存档 `data["dongtian"]` 段；`debug_age_plot` 测试拨快。**v2 仓库（储物箱）**：**StorageChest** (`src/nodes/storage_chest.*`) 交互节点（x=285 避开出生点下落走廊——x=260 时玩家右缘 248 蹭箱左缘 247，传送离开触发 body_exited 误清提示），贴近显 `[X] 打开仓库`；**StoragePanel** (`src/nodes/storage_panel.cpp`，CanvasLayer 115，nodes.cppm 导出) 双栏（背包|仓库）↑/↓ 选 **Q/E 切栏** X 移送整堆 ESC/O 关（打开暂停，GameMenu 防抢 ESC 守卫 + DongtianManager O 键守卫；切栏走 `_input` 原始 Q/E，与 GameMenu 翻页一致，←/→ 留给页内横向导航），48 槽自持于 Manager（`get_storage_slot/deposit_from_player/withdraw_to_player`），存档 `data["dongtian"].storage` 段；`scripts/test_dongtian_storage.gd`。**v3 聚灵阵**：洞天内打坐修为 ×N（`Player::get_dongtian_meditate_mult` 挂 `get_meditate_rate`，炼虚 ×2.0 每境 +0.25），打坐提示显「聚灵阵×N」，灵泉旁阵纹视觉。**v4 扩张经营**：**扩张碑 ExpandMonument** (`scripts/spots/expand_monument.gd`，X 灵石购买开辟灵田 **6→12 块**，价格递增下品基准，走 CurrencySystem 四阶钱包，已满拒买) + **阵眼 JlzEye** (`scripts/spots/jlz_eye.gd`，X 升级聚灵阵 **0→2 级**，每级打坐倍率 +0.5，上品×5/×15)；Manager `BASE_PLOTS 6/MAX_PLOTS 12`、`get_expand_cost/expand_plot/get_jlz_upgrade_cost/upgrade_jlz/get_jlz_bonus`；存档段扩展。**设施补全**：**灵泉打坐点 MeditateSpot**（`scripts/spots/meditate_spot.gd`，x=415 灵泉旁，X 模拟 cultivate 走既有打坐管线——提示激活期 attack_just_pressed 被交互压制不出刀，入坐/收功同键，倍率吃 `get_dongtian_meditate_mult`）+ **丹房 PillLab**（`scripts/spots/pill_lab.gd` + `pill_lab_panel.gd`，x=316，X 开 PillLabPanel=GDScript 版炼丹页：GridList 3 列卡片复用 AlchemySystem `get_recipe_list/craft/get_last_message`，↑/↓←/→ 选方 X 炼制 ESC/O 关，打开暂停；GameMenu/DongtianManager 按节点名 `PillLabPanel` 防抢 ESC/O；`open_frame` 屏蔽打开帧 X，防开门同帧自动炼制默认丹方）+ **灵植采集点×2**（`scripts/spots/dongtian_herb_spot.gd`，浮空苗圃单向高台 x=296/420：聚灵草×2·120s / 千年灵芝×1·600s，X 采集入包+喂练气，枯萎现实时间复生；Manager `get_herb_spot/gather_herb_spot/debug_age_herb_spot`，存档 `data["dongtian"].herb_spots` 段）；`scripts/test_dongtian_facilities.gd`。**v5 药童+灵兽栏（session 022）**：**药童**（`scripts/spots/yao_tong.gd`）委托照料后自动收获成熟灵田入洞天仓库（0.5s 一拍常驻照看，玩家在外也收；采收同喂练气，仓库满则留地）；**灵兽栏**：灵兽闯阵随机入侵事件中，贴近半血以下入侵灵兽按 X **降伏**入驻（打服才肯降伏），每只打坐倍率 +5% 上限 3 只，栏满拒伏；存档 `data["dongtian"]` 段。**v6 傀儡 NPC**：灵石激活（下品×1500，`activate_puppet`），双模式——**驻守**=灵田生长 +50%（时长÷1.5，无实体）/ **随行**=弱化分身实体出战（木质 tint 区别于金色毫毛分身，战毁 60s 冷却重召，跨洞天/外界自动收回重挂锚点）；存档持久
- **数据外抽** (`design/data-externalization.md`) — 全系统摸底 16 系统/170+ 条，P0-P2 已全部 JSON 化（2026-08-28 补齐 realms.json 境界参数：caps/stats/期数/灵力基底/混元/回复率）；**session 023 写死表清零**——artifacts/shops/grants/combos/寿元(realms.json 字段) 五表外抽，全走「FileAccess 直读+硬编码兜底」（词缀/阵点先例同模式）；**session 024 调参收口+i18n 首轮**——`smithing.json`（熔炼炉装备/法宝铸造 8 配方+强化费用参数）、`tuning.json`（六段：tribulation 三灾间隔伤害/nurture 温养/dan_du 丹毒/aura 威压灵压/sustenance 饱食安全区/magnet 磁吸，散落 constexpr 收拢逐键覆盖）、UI 文本池接 LOC（见 i18n 条）。状态总表已更新
- **纳戒磁吸** (`src/nodes/item_pickup.*` + `herb_node.*`) — 炼气解锁后 **120px** 内（`data/tuning.json magnet.range_base`，150 为速度上限档）掉落物/草药自动飞向玩家，渐加速，接触即拾取（草药跳过 X 交互）；速度随境界缩放 `1 + realm × 0.3`（炼气 1.3x → 天尊 4.6x）；未解锁时零开销
- **HUD 消耗品栏** 移至屏幕左下角（x=8, y=246），右端(x=138)对接技能栏左端
- **HUD U/I 冷却指示器** 位于右上角（法则条已移底中），就绪亮色/冷却灰+秒数
- **GameMenu 能力页** 新增「战技」分区（威压 U / 灵压 I，始终可用）

### Input Map

**UI 文本池 i18n（session 024 首轮）**：`LOC()` 查 `data/locale_en.json`（首轮 367→738 键，EN 翻译含页签/提示行/键位标签/境界·物品·敌人·能力·buff·法宝·洲数据名全套；**轮2 补物品 desc 61 键→799**——items.json 47 缺失清零+item_database 兜底旧文变体 14，数值口径抽查零漂移，C++ 零改动：desc 唯一渲染点 inventory_panel 首轮已包 LOC 且热切重取已通）；静态表**渲染期**包裹、`language_changed` 回调重取即时重译；**红线规范**：InputMap action 名/ConfigFile 段键/存档规范值（图鉴备注已修为存中文原文+显示 LOC、`boss_dead:` flag、pd/cd/data 键）一律裸字符串——此前 62+21 处 action 名误包 LOC 已解包（存档读写不对称 8 处同修）；**轮3 补 GDScript spots 42 键→870**——新增 `scripts/loc.gd` 复用 Localization（`translate` 已绑定），洞天灵田/阵眼/灵泉/丹房/灵植/药童/傀儡及炼体点 9 脚本先译模板再填数值，NPC 标签/气泡与丹房面板随 `language_changed` 重取，丹房结果颜色改用 `craft()` 返回值而非中文文案判断；城镇过渡提示 +1→871；**已知遗留**：其余 GDScript 动态拼串与 UI 皮肤外配（后续轮）；**物品兜底已同步（2026-11-26）**：补齐 8 个后加物品，修正装备属性与丹药/食物价格及效果文案，`get_item_info` 补全装备字段，`test_item_fallback.gd` 在无 DataLoader 场景校验 49 物品全字段一致。

**键位配置 UI（session 022）**：设置页「键位」子页——InputMap 运行时改绑 32 项、冲突拒绑、`user://keybinds.cfg` 持久化、恢复默认；以下均为默认键位。

方向键移动（WASD 已腾出给技能槽，DNF 式），X 普攻+交互+菜单确认合一（交互优先；采集/储物箱/背包使用装备/炼丹/设置确认都用 X，菜单内暂停不冲突；**门口传送门交互已改用 ↑**，X 不进门），C 跳跃（空中再按=飞行），Z 冲刺，ESC 多页菜单（菜单内 **Q/E 翻页**——翻页严格只用 Q/E 任何行都生效，与正常游戏的 Q/E 技能键分属「菜单暂停/正常游戏」两态不冲突，设置页 ←/→ 调节），Space 确认副键。**技能键区（12 槽，QWERTY 上行 0..5 + ASDFGH 下行 6..11，紧凑两排居中）**：Q/W/A/S 武技、E/R/D/F 法术、T/Y/G 神通、H 仙法（`slot_type()` 分组门控；B 切法宝页时 ASDFGH=法宝槽 0..5，QWERTY 上行仍技能）。**功能键区**：U 威压、I 灵压、L 打坐修炼（修为封顶自动请求机缘突破）、O 进出洞天（炼虚解锁）、B 切法宝页。数字键 1~6 消耗品快捷栏

### Collision Layers

| Layer | Name | Used By |
|---|---|---|
| 1 | Ground | World geometry |
| 2 | One Way Platform | Pass-through platforms |
| 3 | Player | Player body |
| 4 | Enemy | Enemy body |
| 5 | Player HitBox | Player attacks → detected by Enemy HurtBox |
| 6 | Enemy HitBox | Enemy attacks → detected by Player HurtBox |

### Key System Interactions

- **战斗**: Player.attack() → HitBox 激活（monitoring 关→开重扫重叠，每次激活都重新结算）→ **HitBox 侧驱动伤害**：检测到 HurtBox 即在 hurtbox 上 emit `hurtbox_hit` → owner take_damage（单边结算，HitBox 另发 hit_landed 给连击）。**不可反过来由 HurtBox 监控 HitBox**——持续重叠不发 exit/enter，只有第一下命中。普攻伤害 = `get_effective_attack() × 连击倍率`（装备/功法/buff/被动/宗门/本命/境界全乘区，与技能口径一致）
- **房间切换**: Player 进入 Portal → 加载目标场景 → Camera 约束更新
- **能力门控**: 获得 Ability → AbilityManager 标记 → 之前不可达的区域变为可达
- **修仙**: 击杀/丹药累积修为 → Q 突破（机缘事件待做）→ 境界提升 → 属性/生命/灵力上限提升 → 新能力解锁
- **掉落**: Enemy 死亡 → SignalBus enemy_killed → DropSystem roll 掉落表 → ItemPickup

后续计划与 OOP 抽取候选见 `design/roadmap.md`。
