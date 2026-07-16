# 当前美术素材状态

更新日期：2026-07-16

本文记录当前项目的美术素材库存、正式选用状态、代码接入状态、剩余缺口和建议优化顺序。详细的目标文件规格仍以 [`art-assets-checklist.md`](art-assets-checklist.md) 为准，来源与许可证的机器可校验数据以 [`code/assets/assets.json`](../code/assets/assets.json) 为准。

## 状态定义

- **备选素材**：可保存在本地仓库根目录下已忽略的 `tmp/` 中，用于筛选和预览；该目录不随仓库分发，也不得作为运行时资源路径。
- **已选素材**：已复制到 `code/assets/`，并在 `code/assets/assets.json` 中登记为 `ready`。
- **已接入代码**：已加入 `code/assets/assets.qrc`，且 `GameWidget` 已实际加载和绘制。
- **尚缺素材**：在 `assets.json` 中仍为 `planned`，正式目标文件不存在。

`ready` 只表示文件和来源登记已经准备好，不代表游戏代码已经使用。

## 总体数字

| 项目 | 数量 | 说明 |
| --- | ---: | --- |
| `assets.json` 登记项 | 67 | 当前完整目标清单 |
| 已选正式素材 | 32 | 状态为 `ready`，文件位于 `code/assets/` |
| 已接入并实际绘制 | 32 | 全部 `ready` 素材已接入 Qt 资源并拥有绘制路径 |
| 已选但未接入 | 0 | 当前没有已选而未接入的正式素材 |
| 尚缺正式素材 | 35 | 状态为 `planned` |

当前正式素材位于已跟踪的 `code/assets/` 中；新增素材前仍必须完成许可证复核，并确认团队可以在仓库中分发对应文件。

## 备选素材位置

`main` 不再包含 `tmp/`。下表保留历史本地筛选路径和结论，后续继续筛选时需由开发者按许可证要求在被 Git 忽略的本地 `tmp/` 中重新准备素材。

| 素材包 | 本地位置 | 大致内容 | 当前用途或结论 |
| --- | --- | --- | --- |
| Anokolisa Pixel Crawler | `tmp/anokolisa-pixel-crawler/` | 181 张 PNG；地图、墙体、角色模块、兽人、骷髅、道具、建筑 | 当前地图与敌人素材的主来源；也适合作为统一玩家风格和补死亡动作的首选 |
| sscary Female Adventurer | `tmp/sscary-adventurers/female/` | 6 方向 Idle、Walk、Dash、Death | 当前 P2 的 Idle/Walk 已选；Dash、Death 尚未选入正式目录 |
| sscary Male Adventurer | `tmp/sscary-adventurers/male/` | 6 方向 Idle、Walk、Dash、Death | 当前 P1 的 Idle/Walk 已选；Dash、Death 尚未选入正式目录 |
| BDragon1727 Effect and FX | `tmp/bdragon1727/effect-and-fx-pixel-all/` | 180 张大型效果图集 | 已从中选择 9 个特效文件；仍可继续筛选死亡、枪口、拾取和扇形弹幕效果 |
| BDragon1727 Fire Bullet | `tmp/bdragon1727/fire-pixel-bullet-16x16/` | 8 张火焰子弹图集 | 尚未正式选用，可作为 Boss 或敌方弹幕的替代方案 |
| BDragon1727 Free Effect and Bullet | `tmp/bdragon1727/free-effect-and-bullet-16x16/` | 火、绿、紫、水 4 张子弹图集 | 绿色和火焰图集已经分别选作玩家与敌方子弹 |
| ElvGames Free Inventory | `tmp/elvgames/free-inventory-asset-pack/` | 246 张 PNG；状态条、图标、物品栏组件 | 已选择 6 张状态条素材；其他图标仍可筛选升级与技能 UI |
| Qoupy Rock/Ore/Gem Nodes | `tmp/qoupy/rock-ore-and-gem-nodes/` | 14 张节点图；普通石头、矿石、宝石 | 5 张普通石头已登记为小障碍物候选；免费版没有破坏动画 |

Kenney Roguelike RPG 包已不再作为候选。

### 历史上单独制作的候选

- 经验球 5 帧循环的历史本地路径：`tmp/bdragon1727/experience-orb-loop/experience_orb_cyan_loop_5f.png`
- 经验球循环预览的历史本地路径：`tmp/bdragon1727/experience-orb-loop/preview.html`
- 经验球处理方式：取 `Part 9/428.png` 第 3 个青蓝色颜色行，保留前 5 帧，删除后 5 帧的碎裂消散部分。
- 当前问题：第 5 帧直接回到第 1 帧仍有轻微缩小跳变，可以改成往返播放，或重新选择更稳定的常驻经验球图标。

Qoupy 的候选详情和哈希曾记录在本地 `tmp/qoupy/rock-ore-and-gem-nodes/source.json`，该记录不再随仓库分发。免费许可证仅允许非商业项目、要求署名，并禁止重新分发素材，因此没有将该素材复制进 `code/assets/`；如需继续评估，必须在本地重新获取并核对许可。

## 已选正式素材

### 已接入并实际绘制

以下首批核心素材已经加入 `assets.qrc`，并由 `GameWidget` 加载。

| 类别 | 正式位置 | 当前代码状态 | 主要问题 |
| --- | --- | --- | --- |
| 地面 | `code/assets/images/arena/arena_floor.png` | 已平铺绘制 | 从原图固定坐标截取 `16x16` tile，选择仍是硬编码 |
| 边界 | `code/assets/images/arena/arena_border.png` | 已作为边框纹理绘制 | 仍是矩形竞技场边框，不是完整地图构图 |
| P1 Idle/Walk | `code/assets/images/characters/player_p1_support*.png` | 已按移动状态切换，6 方向、8 帧 | 行走方向仍取瞄准方向，横移时可能滑步 |
| P2 Idle/Walk | `code/assets/images/characters/player_p2_survivor*.png` | 已按移动状态切换，6 方向、8 帧 | 与 P1 相同；和地图/敌人的 Anokolisa 风格及像素密度不完全一致 |
| P1 最终 Boss | `code/assets/images/characters/player_p1_final_boss.png` | 已播放 6 帧横向动画 | 临时复用兽人战士，缺独立形象、方向和技能动作 |
| 近战敌人 | `code/assets/images/enemies/enemy_chaser.png` | 已播放 6 帧，左右翻转 | 只有水平朝向，不支持上下方向 |
| 远程敌人 | `code/assets/images/enemies/enemy_ranged.png` | 已播放 6 帧，左右翻转 | 没有施法/射击动作和枪口锚点 |
| 协作 Boss | `code/assets/images/enemies/enemy_stage_boss.png` | 已播放 6 帧，左右翻转 | 与最终 Boss 临时复用相近素材，辨识度不足 |
| 召唤小兵 | `code/assets/images/enemies/enemy_summoned_minion.png` | 已播放 6 帧，左右翻转 | 用额外描边区分阵营，尚无专用召唤/死亡动作 |
| 经验球 | `code/assets/images/pickups/experience_orb.png` | 已循环播放 5 帧青蓝图集 | 需要在实际窗口中继续检查循环衔接 |
| 三阶段障碍物 | `code/assets/images/obstacles/obstacle_*.png` | 按耐久选择 Anokolisa 岩石单元 | 逻辑碰撞仍保持大矩形，未缩小为独立石块 |

### 本次接入的子弹、特效和状态条

以下 17 项已加入 `assets.qrc`，并由 `GameWidget` 加载和绘制。

| 类别 | 正式文件 | 数量 | 当前绘制与触发方式 |
| --- | --- | ---: | --- |
| 子弹 | `images/projectiles/projectile_player.png`、`projectile_enemy.png` | 2 | 从 `16x16` 图集单元裁帧绘制，按阵营选择图集 |
| Boss 冲锋 | `effects/boss_charge_warning.png`、`final_boss_charge_warning.png` | 2 | 协作 Boss 与 P1 最终 Boss 的 `isCharging` 状态驱动预警图集 |
| 命中特效 | `effects/hit_fx_player.png`、`hit_fx_enemy.png` | 2 | 相邻快照检测到生命值下降时，在受击实体位置播放一次 |
| 障碍破碎 | `effects/obstacle_break_fx.png` | 1 | 相邻快照检测到障碍物消失时，在原碰撞区域中心播放一次 |
| 召唤/生成 | `effects/summon_fx.png`、`spawn_fx.png` | 2 | 新出现的召唤小兵播放法阵，普通新敌人播放生成特效 |
| 升级/变身 | `effects/level_up_fx.png`、`transform_fx.png` | 2 | P2 等级提升和 P1 切换至最终 Boss 形态时播放一次 |
| 普通生命条 | `ui/health_bar_frame.png`、`health_bar_fill.png` | 2 | 玩家和普通敌人头顶条使用框体，填充部分按生命比例裁剪 |
| Boss 生命条 | `ui/boss_health_bar_frame.png`、`boss_health_bar_fill.png` | 2 | 协作 Boss 或最终 Boss 存在时，在场地顶部绘制长条 |
| 经验条 | `ui/experience_bar_frame.png`、`experience_bar_fill.png` | 2 | P2 头顶经验条使用框体，填充部分按经验比例裁剪 |

特效图集统一按 `64x64` 单元裁帧，使用已记录的帧数和颜色行播放。一次性效果由 View 侧维护短时事件队列，不改变 Model 或 ViewModel 的接口。

## 尚缺的正式素材

当前 35 个 `planned` 项按用途分组如下。

### P0：直接影响战斗画面

经验球与三阶段障碍物已提升为正式素材。障碍视觉使用 Anokolisa 的可分发 `Rocks.png` 图集，未使用许可证禁止重新分发的 Qoupy 候选。当前仍保留大矩形碰撞体，后续若改为独立小石头才需要同步修改 Model 尺寸与生成规则。

### P1：战斗反馈特效

- `effects/boss_fan_burst_fx.png`
- `effects/final_boss_fan_burst_fx.png`
- `effects/muzzle_flash_player.png`
- `effects/muzzle_flash_enemy.png`
- `effects/death_fx_enemy.png`
- `effects/death_fx_boss.png`
- `effects/experience_pickup_fx.png`

这些缺口大部分可能从现有 Anokolisa 动作和 BDragon1727 效果库中解决，不一定需要继续下载新包。

### P1：HUD、技能和提示

- 头像：`portrait_p1_support.png`、`portrait_p2_survivor.png`、`portrait_p1_final_boss.png`
- 等级与升级：`level_badge.png`、`upgrade_damage.png`、`upgrade_fire_rate.png`、`upgrade_move_speed.png`
- 技能：`ability_fan_burst.png`、`ability_dash.png`、`ability_summon.png`、`cooldown_mask.png`
- 操作辅助：`crosshair.png`
- 阶段横幅：`banner_boss_fight.png`、`banner_final_battle.png`
- 状态遮罩：`overlay_paused.png`、`overlay_defeated.png`、`overlay_victory.png`

ElvGames 包可以继续用于升级和技能图标，但需要先统一图标底框、颜色和尺寸，避免直接混用不同套系。

### P2：程序和按键展示

- `ui/app_icon.png`
- `ui/app_icon.ico`
- `ui/keys_wasd.png`
- `ui/keys_arrows.png`
- `ui/key_mouse_left.png`
- `ui/key_f.png`
- `ui/key_g.png`
- `ui/key_h.png`
- `ui/key_p.png`
- `ui/key_r.png`
- `fonts/game_ui_font.ttf`

按键图标和自定义字体不影响核心可玩闭环，可以最后处理。若时间不足，优先保留系统字体和文字提示。

## 当前代码表现与优化点

### 1. 玩家动作方向和瞄准方向没有真正分离

当前代码只检测“是否移动”，播放 Walk 还是 Idle；具体动画行始终来自 `player.aimDirection`。因此玩家向左移动但向右射击时，脚步仍朝右播放，看起来像滑动。

建议优先选择一种方案：

1. 短期方案：View 根据相邻快照的位置差计算移动方向，移动时按移动方向播放全身 Walk；停止时按瞄准方向播放 Idle。
2. 完整方案：使用同一套模块化角色素材，身体/腿按移动方向播放，武器或上半身按瞄准方向绘制。需要素材支持分层，并为每个方向记录武器与枪口锚点。

用户已经倾向让玩家角色与地图同用 Anokolisa 素材。这样能统一像素密度和动作风格，但需要先制作完整的角色合成表，不能直接把当前 sscary 图集替换文件名。

### 2. 敌人只有左右方向

敌人方向由前后位置的 `deltaX` 决定，只做水平翻转。向上或向下移动时不会改变朝向，远程敌人也没有独立攻击方向。

短期可继续使用横向跑步图，保证小怪可读性；后续若选择多方向敌人素材，应由 Model/ViewModel 快照提供 facing 或 velocity，避免 View 猜测瞬时方向。

### 3. 碰撞范围、角色中心和枪口锚点需要统一

当前角色贴图以逻辑位置为矩形中心绘制，瞄准线也从角色中心出发。素材的视觉脚底、身体中心和武器位置并不一定与画布中心相同。

建议为每种角色建立轻量元数据：

- `frameSize`、`frameCount`、方向行映射和帧率。
- `feetAnchor`：角色逻辑位置在贴图中的位置。
- `hurtRadius`：仅用于调试显示，不跟贴图外框绑定。
- `weaponAnchor` 和每方向 `muzzleOffset`：绘制武器、枪口闪光和子弹起点。

只调整贴图和枪口闪光的显示属于 View 工作；如果实际子弹碰撞轨迹也要从枪口出发，则必须同时修改 Model 的发射起点，不能只改 View。

### 4. 小障碍物不是纯 View 替换

当前 Model 中的障碍物是较大的矩形碰撞区域，View 也按整个矩形绘制。把它直接换成 `16x16` 到 `48x32` 石头会出现“图片很小但空气墙很大”的问题。

改用小石头时至少需要：

- Model 调整障碍物数量、位置、矩形尺寸、生命值和生成间距。
- Snapshot 保留与贴图匹配的 bounds，或增加视觉变体 ID。
- View 按脚底/底边对齐石头，不按碰撞矩形任意拉伸。
- 决定是否保留三阶段损坏外观；若不保留，可用耐久条、闪白和破碎特效表达受损。

### 5. 特效缺少统一播放与事件来源

当前所有角色动画共用 `hud.elapsedSeconds * 8`，没有独立动画状态。循环动画可以直接按时间播放，但命中、死亡、刷怪、拾取、升级等一次性特效需要可靠的事件或状态边沿。

- 冲锋预警可以利用已有 `isCharging`，并在 `Part 9/448.png` 约第 4 帧达到最大扬尘时开始前冲。
- 命中、死亡、生成、拾取和升级建议由 ViewModel 暴露短时事件或带时间戳的视觉事件，View 只负责播放。
- 每个实体应有独立的动画起始时间，避免所有敌人和特效完全同步。
- 一次性特效结束后应自动清理，不能依赖全局循环帧。

### 6. 已选 UI 条尚未使用

生命条、Boss 条和经验条均已选好，但当前仍由 `QPainter` 画纯色矩形。接入时需要把 frame 作为边框，把 fill 按比例裁剪或采用九宫格拉伸；不要直接把 `64x16` 整体横向拉伸成任意宽度。

### 7. 临时角色需要提升辨识度

协作 Boss 与 P1 最终 Boss 都临时使用 Anokolisa 兽人战士相关素材，普通敌人也只使用 Run 图。后续至少要补：

- 协作 Boss 与最终 Boss 的独立轮廓或配色。
- 远程敌人的攻击动作。
- 普通敌人和 Boss 的死亡动作。
- 召唤小兵与普通骷髅的阵营区分，不只依赖圆形描边。

### 8. 许可证和来源索引需要收尾

- Anokolisa 和 ElvGames 的条款副本已经保存在 `code/assets/source/licenses/`。
- sscary 和 BDragon1727 下载包未附完整许可证文本，发布或提交素材前必须复核 itch.io 页面条款。
- Qoupy 免费包禁止再分发，只能作为本地候选，除非获得额外授权或确认最终交付方式符合其条款。
- 原 `tmp/ASSET-SOURCES.md` 已随临时素材清理删除；正式素材来源以 `code/assets/assets.json` 和 `code/assets/source/licenses/` 为准，本地候选不得作为可分发来源索引。

## 建议执行顺序

1. 先确认角色美术路线：保留 sscary，还是切换到与地图一致的 Anokolisa 模块化角色。未确认前不要继续制作枪口锚点和角色特效。
2. 把已选的两类子弹和经验球候选接入，先消除战斗中的圆形占位。
3. 决定障碍物改成小石头后的 Model 尺寸与数量，再选择可提交的石头素材。
4. 建立通用 spritesheet 描述和一次性视觉事件播放机制，然后集中接入现有 9 个特效。
5. 接入生命条、Boss 条和经验条，之后再补技能图标、头像和阶段横幅。
6. 最后处理应用图标、按键图标、自定义字体和更多装饰效果。

## 验证入口

素材登记校验：

```sh
cmake -P scripts/validate-assets.cmake
```

代码接入素材后还应执行 Debug 构建、GUI 烟测和实际窗口检查，确认：

- Qt 资源路径加载成功，没有回退到几何占位。
- 像素图使用最近邻缩放，没有模糊。
- 动画裁帧没有越界，方向行映射正确。
- 贴图、碰撞范围、脚底锚点和枪口位置在不同方向上一致。
- Debug 和 Release 构建均不依赖 `tmp/` 或 Windows 下载目录。
