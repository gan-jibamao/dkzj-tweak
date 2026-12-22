# dkzj-tweak — 弹壳战机 (com.survivor.acecn) iOS 辅助

Unity 2022.3 IL2CPP · arm64 thin · metadata v31 · 目标版本 **1.7.0 (build 2)** · roothide(TweakInject)

悬浮球 + 面板「战机助手 v0.3」，8 项实时开关。

## 功能（v0.3）

| 控制 | 实现（il2cpp hook） |
|---|---|
| 无敌锁血 | `EntityHero.set_CurrentHp`：新值 < 当前 HP → 钳回当前值 |
| 伤害倍率 1–50 | `EntityCharacter.set_CurrentHp`（非 hero）：`v = cur − (cur−v)×N` |
| 攻击倍率 1–20 | `AttributeData.GetAttack` 返回值 ×N |
| 移速 1–5 | `AttributeData.GetMoveSpeed` ×N |
| 攻速 1–5 | `AttributeData.GetAttackSpeed` ×N |
| 经验倍率 1–10 | `HeroComponentExp.AddExp(FP)` 参数 ×N |
| 暴击 100% | `AttributeData.GetCritRate` → 1.0 (FP=65536) |
| 秒杀 100% | `AttributeData.GetSecKillRate` → 1.0 |

**第 2 页**（面板右上「下一页」切）：

| 控制 | 实现（il2cpp hook） |
|---|---|
| 超级暴击 100% | `AttributeData.GetSuperCritRate` → 1.0 |
| 暴伤倍率 1–10 | `AttributeData.GetCritValue` ×N |
| 血量上限 1–10 | `AttributeData.GetHpMax` ×N |
| 掉落倍率 1–5 | `AttributeData.GetSupperDrop` ×N |
| 子弹速度 1–5 | `AttributeData.GetOnlyBulletSpeed` ×N |
| 攻击范围 1–5 | `AttributeData.GetAttackDistance` ×N |
| 超暴伤 1–10 | `AttributeData.GetSuperCritValue` ×N |
| 减伤 1–10 | `AttributeData.GetHurtDecrease` ×N |
| 击退 1–5 | `AttributeData.GetHitBackPower` ×N |
| 子弹寿命 1–5 | `AttributeData.GetBulletLifeRange` ×N |

| **自动选技能** | hook `BaseSkillSelectViewModule.OnOpen(data)` → 读 `RandomSkillResult.<ShowSkills>k__BackingField` (List<int>) 第一个 id → 调 `OnSelectSkill(id, null)`（按实例类选 kb/kd 的指针）；第 3 页开关 `自动选技能`（默认开） |

| 拾取范围 1–5 | hook `DropItemEntity.OnUpdateCheckRange` → `AbsorbRange` 字段 ×N（memo 防叠乘）|
| 僚机 CD 清零 | 每帧 `EntityHero._wingSkillCdTime`/`_curWingSkillTime`=0 + `get_IsWingEnergyFull`→true |
| 无限刷新 | `RandomSkillResult.RefreshCount` 每帧写 99（OnOpen 时记下 data 指针）|
| 免广告领奖 | hook `HotFix.ADModuleMgr.CheckAndPlayVideo(source, onClose)` → 不播广告，直接调 `onClose(true)`（每天次数仍受服务器 `PurchaseCountFull` 限制）|

- **状态持久化**：18 个开关/滑块存 `NSUserDefaults`（key `dk_god`/`dk_dmg`/…），面板打开时恢复并立即 `dk_set_*` 生效。

- UI：RK 手写 UIKit（`src/mini_uikit.h`）：球 ✈️ (12,160,60×60) 可拖 → 面板 250×470；每 0.8s rehost 到当前 keyWindow。
- **去探针**：不写任何日志/命令文件；DKUI 直接调同 dylib 的 `dk_set_god/dmg/atk/speed/aspd/exp/crit/seckill`。

## 目录

| 路径 | 说明 |
|---|---|
| `src/DKProbe.c` | 探针本体：il2cpp API 桥、hook、setter |
| `src/DKUI.m` + `src/mini_uikit.h` | 悬浮球 + 面板 |
| `src/build.sh` | `sh build.sh` → `DKProbe.dylib`（clang + lld，arm64-apple-ios15.0） |
| `src/DKProbe.plist` | Filter `com.survivor.acecn` |
| `pkg/` | deb 根（DEBIAN/control + usr/lib/TweakInject/DKProbe.{dylib,plist}） |
| `tools/build_deb.sh` | `sh tools/build_deb.sh` → `dist/com.minis.dkzj_<ver>_iphoneos-arm64e.deb` |
| `tools/mdparse.py` | global-metadata.dat v31 解析（31477 类） |
| `dist/` | 已打好的 deb |

## 构建

```sh
cd src && sh build.sh                 # → DKProbe.dylib（需 clang/lld/llvm-strip）
cd .. && sh tools/build_deb.sh        # → dist/com.minis.dkzj_0.3_iphoneos-arm64e.deb
```

部署：deb 或直接把 `DKProbe.dylib` + `DKProbe.plist` 放 `/usr/lib/TweakInject/`（chmod 755 / 644）。

## 关键事实（踩坑记录）

- **HotFix.dll / HotFixBattle.dll 不在运行时 domain assemblies（152/154）** → 必须 `il2cpp_domain_assembly_open(domain, "HotFix.dll" / "HotFixBattle.dll")` 才能查到 `HotFix.BattleLogic.*`。
- **full generic sharing**：很多 `methodPointer` 是跨类共享 thunk，rgctx 在参数后寄存器（0 参 x1、1 参 x2、3 参 x4…）。hook 要 `il2cpp_class_is_assignable_from` 过滤 + 透传 rgctx。
- `il2cpp_class_from_name` 启动 ~3s 调会卡死线程 → `sleep(18)` 后再 auto install；**hook 里禁止调 il2cpp 元数据 API**（会死锁）。
- `GetPlayer(wc,0)` 直接调会挂死 → hero 指针改从 hook 的 `self` 拿（`note_hero`）。
- `get_IsInvincible` 强返 1 会锁住飞机移动 → 已弃用。
- 游戏进后台即挂起/被杀；交互必须与 `launch_app` 同一条命令内完成。
- 关键偏移：`EntityCharacter._currentHp @ +0x1a8`（long）；`TakeDamageData.<HurtValue> @ +0x30`（负数=伤害）；`BattleLogicWorld._worldContext @ +0x10`；`CharacterComponentMovement._moveSpeed @ +0x78`（FP）。
- ⚠ 属性 getter（GetAttack/GetMoveSpeed/…）未按敌我过滤（AttributeData 是公共属性表）。

## 版本

- **v0.28** — 移除「自动选技能」开关（hook_base_open / g_sel_base / g_sel_danke 全删）。开关 6 个：无敌锁血/暴击/秒杀/超级暴击/免广告领奖/开局结算。
- **v0.29** — 移除「开局结算」开关（g_instant / get_BattleMgr / OnProgressFinish 调用全删）。开关 5 个：无敌锁血/暴击/秒杀/超级暴击/免广告领奖。
- **v0.27** — 移除「血量上限」滑块（GetHpMax ×N 全局钩子 — 会影响「星际奇遇」玩法）。滑块 23 个。
- **v0.26** — ①金币/战斗经验滑块上限 10→100；掉落倍率 5→10；②重新加回「开局结算」开关（dk_instant）：战斗内 BLW.Update 跑 120 帧后 BattleWorldContext.get_BattleMgr → OnProgressFinish。第4页：拾取范围/免广告领奖/金币/战斗经验/开局结算。
- **v0.25** — 滑块改名：结算金币 →「金币」，结算经验 →「战斗经验」（对齐游戏叫法）。
- **v0.24** — 新增两个滑块「结算金币」「结算经验」（1–10）：hook `SinglePlayerBattleEndEvent.get_Gold` / `get_Exp` → 返回 ×N（结算界面数字 + 上报 `exp_earn` 一起放大）。第4页：拾取范围 / 免广告领奖 / 结算金币 / 结算经验。
- **v0.23** — 移除「子弹全屏」（全屏连锁碎击）与「锁等级 Lv.1」两个开关；面板回到 6 开关（无敌锁血/暴击/秒杀/超级暴击/自动选技能/免广告领奖）。第4页 = 拾取范围滑块 + 免广告领奖。
- **v0.20** — 撤掉 tweak 内「自动刷关」（改由外部脚本 `autoplay.py` 全自动：OCR+点击，处理开始/选择武器/战斗补给/结算）。回到 8 开关。
- **v0.19** — 新增「自动刷关」开关（`dk_autoplay`）：hook `BattleResultViewMainModule.OnOpen` → 2s 后调 `OnClickClose` 关结算，5s 后调 `MapViewModule.OnClickStartBtn` 自动开下一把；定时走 `dispatch_after_f` 主队列。调试日志 `dk_dbg.log`（RESULT_OPEN/CLOSE_CALL/START_CALL/MAP_OPEN，跑通后删）。
- **v0.18** — 「子弹全屏」重做：hook `EntityCharacter.OnUpdate` 每帧记录活怪（g_mons/g_frame）；`hook_UpdateHp` 里怪物挨打时同一份 `TakeDamageData` 对全屏其他活怪各打一遍（伤害倍率+秒杀率照常叠加）→ 一枪清屏。v0.17 的 SetScaleAndReShape 路作废（游戏传的 realScale 恒 0）。
- **v0.17** — 新增「子弹全屏」开关（`dk_bscreen`）：hook `EntityBullet.SetScaleAndReShape(realScale)`，开关开时 `realScale *= 30` → 子弹判定/模型巨化 → 全屏覆盖。第4页：拾取范围 / 免广告领奖 / 锁等级 Lv.1 / 子弹全屏。
- **v0.16** — 新增「锁等级 Lv.1」开关（`dk_locklv`）：hook `HeroComponentExp.AddExp` 直接吞掉经验 → 永不升级 → 不弹选技能弹窗，靠伤害倍率一路打。第4页：拾取范围滑块 + 免广告领奖 + 锁等级 Lv.1。
- **v0.15** — 撤「僚机 CD 清零」（每帧写 hero 字段同类风险）。第4页 = 拾取范围滑块 + 免广告领奖开关。
- **v0.14** — 撤「无限刷新」（每帧写 RandomSkillResult.RefreshCount=99 会卡住选卡界面 → 自动选技能失效）。第4页剩 拾取范围 / 僚机CD清零 / 免广告领奖。
- **v0.13** — 撤「无限领」GetLeftAdCount hook（服务器 `ErrorCode.PurchaseCountFull` 校验，客户端无效）；保留免广告领奖。
- **v0.12** — 免广告领奖：hook `HotFix.ADModuleMgr.CheckAndPlayVideo(source, onClose:Action<bool>)` → 开关开时不播广告直接调 `onClose(true)`（实测成了）。
- **v0.11** — 第 4 页 + 「免广告领奖」开关（`dk_noad`）。
- **v0.10** — 撤无限体力（服务器 `VitalityIsNotEnough` 校验，客户端改无效）。
- **v0.9** — 无限体力修（get_UserVitality 返回 Proto.Common.UserVitality 对象，改 value_/maxValue_）。
- **v0.8** — 第 4 页：拾取范围 / 僚机 CD 清零 / 无限刷新 / 无限体力（四页循环，22 滑块 + 8 开关）。
- **v0.7** — 自动选技能（升级「战斗补给」自动拿第一个候选）；第 3 页 + 自动选技能开关。
- **v0.6** — +7 getter（元素暴击率/元素暴伤/幸运/回血量/受击硬直/移速%/子弹速度%）、三页面板（21 滑块 + 5 开关）、全开/还原按钮。
- **v0.5** — 第 2 页扩到 10 项（+超暴伤/减伤/击退/子弹寿命）+ NSUserDefaults 状态持久化（修 `setInteger:forKey:` 参数顺序 bug）。
- **v0.4** — 两页面板：第 2 页 + 超级暴击 / 暴伤倍率 / 血量上限 / 掉落倍率 / 子弹速度 / 攻击范围。
- **v0.3** — 去探针版（删日志/命令文件通道；UI 直调 setter；标题「战机助手 v0.3」）。
- **v0.2** — + 攻击倍率 / 移速 / 攻速 / 经验 / 暴击 / 秒杀；面板 8 项。
- **v0.1** — 无敌 + 伤害倍率 + 悬浮面板（含探针命令通道）。

## 未做

- 自动选技能；属性 getter 的敌我过滤；GitHub Actions 自动打包。
