# 美术素材准备清单


本文根据当前 `code/` 中已经实现的游戏对象、玩法状态和界面信息整理，用于下载、生成、绘制和归档素材。它不包含尚未进入代码的房间生成、联网、地图编辑等扩展设想。

当前画面基准为 `960 x 540`，现阶段所有对象仍由 `QPainter` 几何图形绘制。素材完成后还需要在 Qt 资源文件和 `GameWidget` 中接入，不能仅把图片放入目录。

## 保存约定

建议按以下结构保存：

```text
code/assets/
  images/
    arena/
    characters/
    enemies/
    projectiles/
    pickups/
    obstacles/
  effects/
  ui/
  fonts/
  source/
```

- 运行时图片优先使用透明背景 `PNG`；完整场景背景可以使用不透明 `PNG` 或高质量 `WebP`。
- 所有角色和圆形对象以图片中心为位置锚点，四周保留透明空间。
- 第一版角色建议使用单张、朝右或朝上的俯视图，后续由绘制代码按瞄准方向旋转。
- 如果采用像素风，所有素材统一像素密度并关闭平滑缩放；不要混用高清插画和低分辨率像素素材。
- 下载或生成后，把实际来源 URL 替换表格中的 `https://...`，并填写作者、许可证和修改说明。
- 可编辑源文件保存到 `code/assets/source/`，运行时目录只放导出的最终文件。
- 非原创素材必须确认允许课程展示、修改和仓库分发；不清楚许可证的素材不要提交。

## 来源和许可证登记

运行时素材统一登记在 `code/assets/assets.json`。清单已预置本文中的 65 个目标文件，尚未获得的素材保持以下状态：

```json
{
  "path": "images/characters/player_p1_support.png",
  "status": "planned",
  "origin": "pending",
  "source_url": "",
  "author": "",
  "license": "",
  "license_url": "",
  "notes": ""
}
```

素材下载、生成或绘制并保存后，将 `status` 改为 `ready`，并按实际情况填写：

- `origin`：`original` 表示团队原创，`generated` 表示生成式工具制作，`downloaded` 表示外部下载。
- `source_url`：下载页面或可共享的生成记录链接；下载素材必须填写。
- `author`：原作者、生成者或负责制作的团队成员。
- `license`：优先填写 SPDX 标识，例如 `CC0-1.0`、`CC-BY-4.0`、`MIT` 或 `OFL-1.1`。
- `license_url`：许可证说明页面；允许留空，但外部素材建议填写。
- `notes`：修改内容、生成工具、提示词摘要、署名要求或其他限制。生成素材没有可共享链接时必须在这里记录生成信息。

在仓库根目录运行校验：

```sh
cmake -P scripts/validate-assets.cmake
```

验证器会检查 JSON 格式、重复或越界路径、文件扩展名、状态字段、URL 格式、文件是否存在、ready 素材的作者和许可证，以及运行时目录中是否存在未登记文件。

## P0：核心可玩画面

这一批应最先完成。完成后，当前所有主要几何占位都能替换成贴图。

| 完成 | 素材 | 预期保存路径 | 建议画布 | 当前碰撞/显示基准 | 来源或生成链接 | 作者/许可证 |
| --- | --- | --- | ---: | ---: | --- | --- |
| [x] | 竞技场地面 | `code/assets/images/arena/arena_floor.png` | 960 x 540 | 全场 | [Anokolisa Pixel Crawler](https://anokolisa.itch.io/free-pixel-art-asset-pack-topdown-tileset-rpg-16x16-sprites) | Anokolisa / 自定义条款 |
| [x] | 竞技场边界/围墙 | `code/assets/images/arena/arena_border.png` | 960 x 540 或九宫格 | 场地边缘 | [Anokolisa Pixel Crawler](https://anokolisa.itch.io/free-pixel-art-asset-pack-topdown-tileset-rpg-16x16-sprites) | Anokolisa / 自定义条款 |
| [x] | P1 助战者 | `code/assets/images/characters/player_p1_support.png` | 48 x 48 | 碰撞直径 28 | [sscary Male Adventurer](https://sscary.itch.io/the-adventurer-male) | sscary / 发布前复核页面条款 |
| [x] | P2 幸存者 | `code/assets/images/characters/player_p2_survivor.png` | 48 x 48 | 碰撞直径 28 | [sscary Female Adventurer](https://sscary.itch.io/the-adventurer-female) | sscary / 发布前复核页面条款 |
| [x] | P1 最终 Boss 形态 | `code/assets/images/characters/player_p1_final_boss.png` | 72 x 72 | 碰撞直径 52 | [Anokolisa Pixel Crawler](https://anokolisa.itch.io/free-pixel-art-asset-pack-topdown-tileset-rpg-16x16-sprites) | Anokolisa / 自定义条款 |
| [x] | 近战追踪敌人 | `code/assets/images/enemies/enemy_chaser.png` | 40 x 40 | 碰撞直径 26 | [Anokolisa Pixel Crawler](https://anokolisa.itch.io/free-pixel-art-asset-pack-topdown-tileset-rpg-16x16-sprites) | Anokolisa / 自定义条款 |
| [x] | 远程敌人 | `code/assets/images/enemies/enemy_ranged.png` | 40 x 40 | 碰撞直径 26 | [Anokolisa Pixel Crawler](https://anokolisa.itch.io/free-pixel-art-asset-pack-topdown-tileset-rpg-16x16-sprites) | Anokolisa / 自定义条款 |
| [x] | 协作阶段 Boss | `code/assets/images/enemies/enemy_stage_boss.png` | 80 x 80 | 碰撞直径 56 | [Anokolisa Pixel Crawler](https://anokolisa.itch.io/free-pixel-art-asset-pack-topdown-tileset-rpg-16x16-sprites) | Anokolisa / 自定义条款 |
| [x] | 最终 Boss 召唤小兵 | `code/assets/images/enemies/enemy_summoned_minion.png` | 40 x 40 | 碰撞直径 26 | [Anokolisa Pixel Crawler](https://anokolisa.itch.io/free-pixel-art-asset-pack-topdown-tileset-rpg-16x16-sprites) | Anokolisa / 自定义条款 |
| [x] | 玩家子弹 | `code/assets/images/projectiles/projectile_player.png` | 16 x 16 | 碰撞直径 10 | [BDragon1727 Effect and Bullet](https://bdragon1727.itch.io/free-effect-and-bullet-16x16) | BDragon1727 / 发布前复核页面条款 |
| [x] | 敌方子弹 | `code/assets/images/projectiles/projectile_enemy.png` | 16 x 16 | 碰撞直径 10 | [BDragon1727 Effect and Bullet](https://bdragon1727.itch.io/free-effect-and-bullet-16x16) | BDragon1727 / 发布前复核页面条款 |
| [ ] | 经验球 | `code/assets/images/pickups/experience_orb.png` | 24 x 24 | 碰撞直径 14 | [填写链接](https://...) | 待填写 |
| [ ] | 完好障碍物 | `code/assets/images/obstacles/obstacle_intact.png` | 144 x 104 或九宫格 | 默认约 134 x 97 | [填写链接](https://...) | 待填写 |

## P1：状态和战斗特效

当前模型已经提供了冲锋、技能、生命值、升级和阶段转换状态。部分一次性特效需要接入时增加短时 View 表现状态，但不需要改变核心规则。

| 完成 | 素材 | 预期保存路径 | 建议规格 | 用途 | 来源或生成链接 | 作者/许可证 |
| --- | --- | --- | --- | --- | --- | --- |
| [ ] | 中度损坏障碍 | `code/assets/images/obstacles/obstacle_damaged.png` | 与完好障碍一致 | 生命值不高于 50% | [填写链接](https://...) | 待填写 |
| [ ] | 严重损坏障碍 | `code/assets/images/obstacles/obstacle_critical.png` | 与完好障碍一致 | 生命值不高于 25% | [填写链接](https://...) | 待填写 |
| [x] | 障碍破碎特效 | `code/assets/effects/obstacle_break_fx.png` | 4 至 8 帧图集 | 障碍生命归零 | [BDragon1727 750 Effect and FX](https://bdragon1727.itch.io/750-effect-and-fx-pixel-all) | BDragon1727 / 发布前复核页面条款 |
| [x] | Boss 冲锋预警 | `code/assets/effects/boss_charge_warning.png` | 64 x 64，10 帧 | 协作 Boss 冲锋蓄力/扬尘 | [BDragon1727 750 Effect and FX](https://bdragon1727.itch.io/750-effect-and-fx-pixel-all) | BDragon1727 / 发布前复核页面条款 |
| [x] | 最终 Boss 冲锋预警 | `code/assets/effects/final_boss_charge_warning.png` | 64 x 64，10 帧 | P1 最终 Boss 冲锋蓄力/能量爆发 | [BDragon1727 750 Effect and FX](https://bdragon1727.itch.io/750-effect-and-fx-pixel-all) | BDragon1727 / 发布前复核页面条款 |
| [ ] | 协作 Boss 扇形弹幕 | `code/assets/effects/boss_fan_burst_fx.png` | 4 至 8 帧图集 | 三发扇形弹幕 | [填写链接](https://...) | 待填写 |
| [ ] | 最终 Boss 扇形弹幕 | `code/assets/effects/final_boss_fan_burst_fx.png` | 4 至 8 帧图集 | F 键五发弹幕 | [填写链接](https://...) | 待填写 |
| [x] | 召唤法阵 | `code/assets/effects/summon_fx.png` | 64 x 64，4 至 8 帧 | H 键召唤两个小兵 | [BDragon1727 750 Effect and FX](https://bdragon1727.itch.io/750-effect-and-fx-pixel-all) | BDragon1727 / 发布前复核页面条款 |
| [ ] | 玩家枪口闪光 | `code/assets/effects/muzzle_flash_player.png` | 24 x 24，2 至 4 帧 | P1/P2 发射子弹 | [填写链接](https://...) | 待填写 |
| [ ] | 敌方枪口闪光 | `code/assets/effects/muzzle_flash_enemy.png` | 24 x 24，2 至 4 帧 | 远程敌人/Boss 射击 | [填写链接](https://...) | 待填写 |
| [x] | 玩家受击 | `code/assets/effects/hit_fx_player.png` | 32 x 32，3 至 6 帧 | 玩家受伤反馈 | [BDragon1727 750 Effect and FX](https://bdragon1727.itch.io/750-effect-and-fx-pixel-all) | BDragon1727 / 发布前复核页面条款 |
| [x] | 敌人受击 | `code/assets/effects/hit_fx_enemy.png` | 32 x 32，3 至 6 帧 | 敌人受伤反馈 | [BDragon1727 750 Effect and FX](https://bdragon1727.itch.io/750-effect-and-fx-pixel-all) | BDragon1727 / 发布前复核页面条款 |
| [ ] | 普通敌人死亡 | `code/assets/effects/death_fx_enemy.png` | 48 x 48，4 至 8 帧 | 普通敌人消失 | [填写链接](https://...) | 待填写 |
| [ ] | Boss 死亡 | `code/assets/effects/death_fx_boss.png` | 96 x 96，6 至 12 帧 | 两类 Boss 死亡 | [填写链接](https://...) | 待填写 |
| [ ] | 经验拾取 | `code/assets/effects/experience_pickup_fx.png` | 32 x 32，3 至 6 帧 | P2 拾取经验球 | [填写链接](https://...) | 待填写 |
| [x] | 升级光效 | `code/assets/effects/level_up_fx.png` | 80 x 80，6 至 12 帧 | P2 升级 | [BDragon1727 750 Effect and FX](https://bdragon1727.itch.io/750-effect-and-fx-pixel-all) | BDragon1727 / 发布前复核页面条款 |
| [x] | P1 变身特效 | `code/assets/effects/transform_fx.png` | 128 x 128，8 至 16 帧 | 进入最终 PvP | [BDragon1727 750 Effect and FX](https://bdragon1727.itch.io/750-effect-and-fx-pixel-all) | BDragon1727 / 发布前复核页面条款 |
| [x] | 敌人生成特效 | `code/assets/effects/spawn_fx.png` | 48 x 48，4 至 8 帧 | 场地边缘刷怪 | [BDragon1727 750 Effect and FX](https://bdragon1727.itch.io/750-effect-and-fx-pixel-all) | BDragon1727 / 发布前复核页面条款 |

## P1：HUD 和界面素材

当前 HUD 主要显示在窗口状态栏中。准备以下素材后，需要把状态栏信息拆成场内 HUD 控件。

| 完成 | 素材 | 预期保存路径 | 建议规格 | 来源或生成链接 | 作者/许可证 |
| --- | --- | --- | --- | --- | --- |
| [ ] | P1 助战者头像 | `code/assets/ui/portrait_p1_support.png` | 64 x 64 | [填写链接](https://...) | 待填写 |
| [ ] | P2 幸存者头像 | `code/assets/ui/portrait_p2_survivor.png` | 64 x 64 | [填写链接](https://...) | 待填写 |
| [ ] | P1 最终 Boss 头像 | `code/assets/ui/portrait_p1_final_boss.png` | 64 x 64 | [填写链接](https://...) | 待填写 |
| [x] | 普通生命条底框 | `code/assets/ui/health_bar_frame.png` | 九宫格或 256 x 24 | [ElvGames Free Inventory](https://elvgames.itch.io/free-inventory-asset-pack) | ElvGames / 要求署名 |
| [x] | 普通生命条填充 | `code/assets/ui/health_bar_fill.png` | 可水平裁剪 | [ElvGames Free Inventory](https://elvgames.itch.io/free-inventory-asset-pack) | ElvGames / 要求署名 |
| [x] | Boss 生命条底框 | `code/assets/ui/boss_health_bar_frame.png` | 九宫格或 480 x 32 | [ElvGames Free Inventory](https://elvgames.itch.io/free-inventory-asset-pack) | ElvGames / 要求署名 |
| [x] | Boss 生命条填充 | `code/assets/ui/boss_health_bar_fill.png` | 可水平裁剪 | [ElvGames Free Inventory](https://elvgames.itch.io/free-inventory-asset-pack) | ElvGames / 要求署名 |
| [x] | P2 经验条底框 | `code/assets/ui/experience_bar_frame.png` | 九宫格或 320 x 20 | [ElvGames Free Inventory](https://elvgames.itch.io/free-inventory-asset-pack) | ElvGames / 要求署名 |
| [x] | P2 经验条填充 | `code/assets/ui/experience_bar_fill.png` | 可水平裁剪 | [ElvGames Free Inventory](https://elvgames.itch.io/free-inventory-asset-pack) | ElvGames / 要求署名 |
| [ ] | 等级徽章 | `code/assets/ui/level_badge.png` | 48 x 48 | [填写链接](https://...) | 待填写 |
| [ ] | 伤害升级图标 | `code/assets/ui/upgrade_damage.png` | 48 x 48 | [填写链接](https://...) | 待填写 |
| [ ] | 射速升级图标 | `code/assets/ui/upgrade_fire_rate.png` | 48 x 48 | [填写链接](https://...) | 待填写 |
| [ ] | 移速升级图标 | `code/assets/ui/upgrade_move_speed.png` | 48 x 48 | [填写链接](https://...) | 待填写 |
| [ ] | 扇形弹幕技能图标 | `code/assets/ui/ability_fan_burst.png` | 48 x 48 | [填写链接](https://...) | 待填写 |
| [ ] | 冲锋技能图标 | `code/assets/ui/ability_dash.png` | 48 x 48 | [填写链接](https://...) | 待填写 |
| [ ] | 召唤技能图标 | `code/assets/ui/ability_summon.png` | 48 x 48 | [填写链接](https://...) | 待填写 |
| [ ] | 技能冷却遮罩 | `code/assets/ui/cooldown_mask.png` | 48 x 48，半透明 | [填写链接](https://...) | 待填写 |
| [ ] | 鼠标瞄准准星 | `code/assets/ui/crosshair.png` | 32 x 32 | [填写链接](https://...) | 待填写 |
| [ ] | Boss Fight 横幅底图 | `code/assets/ui/banner_boss_fight.png` | 640 x 96 | [填写链接](https://...) | 待填写 |
| [ ] | Final Battle 横幅底图 | `code/assets/ui/banner_final_battle.png` | 640 x 96 | [填写链接](https://...) | 待填写 |
| [ ] | 暂停遮罩底图 | `code/assets/ui/overlay_paused.png` | 960 x 540 或可拉伸 | [填写链接](https://...) | 待填写 |
| [ ] | 失败遮罩底图 | `code/assets/ui/overlay_defeated.png` | 960 x 540 或可拉伸 | [填写链接](https://...) | 待填写 |
| [ ] | 胜利遮罩底图 | `code/assets/ui/overlay_victory.png` | 960 x 540 或可拉伸 | [填写链接](https://...) | 待填写 |
| [ ] | 应用图标 PNG | `code/assets/ui/app_icon.png` | 256 x 256 | [填写链接](https://...) | 待填写 |
| [ ] | Windows 应用图标 | `code/assets/ui/app_icon.ico` | 多尺寸 ICO | [填写链接](https://...) | 待填写 |

## P2：键位提示和字体

| 完成 | 素材 | 预期保存路径 | 建议规格 | 来源或生成链接 | 作者/许可证 |
| --- | --- | --- | --- | --- | --- |
| [ ] | WASD 键位组 | `code/assets/ui/keys_wasd.png` | 160 x 96 | [填写链接](https://...) | 待填写 |
| [ ] | 方向键组 | `code/assets/ui/keys_arrows.png` | 160 x 96 | [填写链接](https://...) | 待填写 |
| [ ] | 鼠标左键 | `code/assets/ui/key_mouse_left.png` | 64 x 64 | [填写链接](https://...) | 待填写 |
| [ ] | F 键 | `code/assets/ui/key_f.png` | 48 x 48 | [填写链接](https://...) | 待填写 |
| [ ] | G 键 | `code/assets/ui/key_g.png` | 48 x 48 | [填写链接](https://...) | 待填写 |
| [ ] | H 键 | `code/assets/ui/key_h.png` | 48 x 48 | [填写链接](https://...) | 待填写 |
| [ ] | P 暂停键 | `code/assets/ui/key_p.png` | 48 x 48 | [填写链接](https://...) | 待填写 |
| [ ] | R 重开键 | `code/assets/ui/key_r.png` | 48 x 48 | [填写链接](https://...) | 待填写 |
| [ ] | UI 字体 | `code/assets/fonts/game_ui_font.ttf` | TTF/OTF | [填写链接](https://...) | 待填写 |

## 可选动画扩展

当前代码尚未提供移动、受击、死亡等动画状态机。只有在静态素材已经接入并稳定运行后，再制作以下动画：

- `player_p1_support_walk.png`：P1 行走图集。
- `player_p2_survivor_walk.png`：P2 行走图集。
- `player_p1_final_boss_walk.png`：最终 Boss 移动图集。
- `enemy_chaser_walk.png`：追踪敌人移动图集。
- `enemy_ranged_walk.png`：远程敌人移动图集。
- `enemy_stage_boss_walk.png`：协作 Boss 移动图集。
- `enemy_ranged_attack.png`：远程敌人攻击图集。
- `enemy_stage_boss_attack.png`：协作 Boss 攻击图集。

建议每个动作先做 4 至 8 帧。若需要四向或八向动画，必须先确认代码是否按移动方向、瞄准方向或两者组合选择动画，避免提前生成无法正确映射的图集。

## 接入前检查

- [ ] 图片背景透明、边缘无异常白边或黑边。
- [ ] 同类角色的视角、光源方向和像素密度一致。
- [ ] 角色视觉脚底/中心与图片中心锚点匹配。
- [ ] 图片主体没有超出碰撞体太多，避免出现“看起来命中但没有伤害”。
- [ ] 文件名与本清单完全一致，仅使用 ASCII 小写字母、数字和下划线。
- [ ] 来源链接、作者、许可证和修改记录已经填写。
- [ ] 对应 `assets.json` 条目已经从 `planned` 改为 `ready`。
- [ ] 已确认许可证允许将素材提交到课程项目仓库。
- [ ] 已执行 `cmake -P scripts/validate-assets.cmake` 且校验通过。
- [ ] 已添加 Qt `.qrc` 或等效 CMake 资源接入配置。
- [ ] Debug 和 Release 均能加载资源，工作目录变化时也不会丢图。
- [ ] Windows 和 WSL 至少各验证一次资源路径和大小写。

## 数量摘要

- P0 核心素材：13 项。
- P1 战斗状态和特效：18 项。
- P1 HUD 和界面素材：25 项。
- P2 键位和字体：9 项。
- 当前 JSON 清单：67 项（包含额外登记的 P1/P2 Walk 图集），其中 28 项 ready、39 项 planned。

优先完成 P0，再根据演示效果从 P1 中选择高价值项目。课程工期内不建议一开始就追求全部 65 项完成。
