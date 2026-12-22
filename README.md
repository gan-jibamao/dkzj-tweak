# dkzj-tweak — 弹壳战机 iOS 辅助 tweak

> 《弹壳战机》(`com.survivor.acecn`) 1.7.0 (build 2) · Unity 2022.3 IL2CPP (arm64 thin) · iOS 16.2
> 适用于 roothide Dopamine (TweakInject) 越狱环境；通过 il2cpp 运行时 hook + 悬浮球面板实现。

## 功能（v0.30）

**滑块（23 个，四页循环，值 1–N 为倍率）**

| 页 | 滑块 |
|---|---|
| 1 | 伤害倍率 1–50 · 攻击倍率 1–20 · 移速 1–5 · 攻速 1–5 · 经验倍率 1–10 |
| 2 | 暴伤倍率 1–10 · 超暴伤 1–10 · 掉落倍率 1–10 · 子弹速度 1–5 · 攻击范围 1–5 · 减伤 1–10 · 击退 1–5 · 子弹寿命 1–5 |
| 3 | 元素暴击率 1–5 · 元素暴伤 1–10 · 幸运 1–10 · 回血量 1–10 · 受击硬直 1–5 · 移速% 1–5 · 子弹速度% 1–5 |
| 4 | 拾取范围 1–5 · 金币 1–100 · 战斗经验 1–100 |

**开关（5 个）**：无敌锁血 · 暴击 100% · 秒杀 100% · 超级暴击 100% · 免广告领奖
**其它**：第 1 页「全开 / 还原」按钮；NSUserDefaults 持久化（key 前缀 `dk_`）。

## 挂钩一览（il2cpp / `MSHookFunction`）

| 功能 | 挂钩 |
|---|---|
| 无敌锁血 | `EntityHero.set_CurrentHp` → 新值 < 当前 HP 时钳回当前值 `_currentHp@+0x1a8` |
| 伤害倍率 | `EntityCharacter.set_CurrentHp`（非 hero）→ `v = cur − (cur−v)×N` |
| 攻击/移速/攻速/暴击/秒杀/暴伤/超暴击/暴伤倍率/掉落/子弹速/攻击范围/减伤/击退/子弹寿命/元素/幸运/回血/硬直/移速%/子弹速% | `HotFix.Common.AttributeData.GetXxx` 返回值（FP，1.0=65536）×N 或置 1.0（暴击/秒杀/超暴击） |
| 经验倍率 | `HeroComponentExp.AddExp(FP)` 参数 ×N |
| 拾取范围 | `DropItemEntity.OnUpdateCheckRange` → `AbsorbRange` ×N |
| 金币 / 战斗经验 | `SinglePlayerBattleEndEvent.get_Gold / get_Exp`、`NormalBattleEndEvent.get_Gold / get_DropGold`、`BattleResultViewMainModule.GetExpAdd` → ×N |
| 免广告领奖 | `HotFix.ADModuleMgr.CheckAndPlayVideo` → 不播广告直接 `onClose(true)`（另 hook `Framework.GameAdsManager.CheckAndPlayVideo`、`GorillaAd.Runtime.AdController.ShowRewardAd`） |

## 目录

```
src/        源码（DKProbe.c = hook 逻辑；DKUI.m = 悬浮球面板；mini_uikit.h = UIKit 手写声明）
pkg/        DEBIAN/control + usr/lib/TweakInject/DKProbe.dylib
tools/      build_deb.sh（打包）；mdparse.py（global-metadata.dat 解析小工具）
dist/       历史构建产物 deb
```

## 构建

```sh
sh src/build.sh          # clang -target arm64-apple-ios15.0 → src/DKProbe.dylib
sh tools/build_deb.sh    # → dist/com.minis.dkzj_<ver>_iphoneos-arm64e.deb
```

需要 clang/lld（支持 arm64-apple-ios 目标）与 `-fuse-ld=lld`。

## 已验证无效（服务器记账，客户端改数字没用）

- 无限体力（`ErrorCode.VitalityIsNotEnough`）
- 每天无限领广告（`ErrorCode.PurchaseCountFull`）
- 补给站领体力（`CanteenClaimRequest`）
- 无限刷新（每帧写 `RandomSkillResult.RefreshCount` 会卡住选卡界面）

## 备注

- 仅用于学习研究，请勿用于商业用途或破坏游戏公平。
- `global-metadata.dat` v31 的类名/方法名是解密明文，可用 `tools/mdparse.py` 辅助查找目标类。
