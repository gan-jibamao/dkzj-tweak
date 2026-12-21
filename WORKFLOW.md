# WORKFLOW — dkzj-tweak

## 开发循环

1. 改 `src/DKProbe.c` / `src/DKUI.m`
2. `cd src && sh build.sh` → `DKProbe.dylib`（clang -target arm64-apple-ios15.0 -O1 + lld，`-Wl,-adhoc_codesign`）
3. 部署（设备 roothide）：
   ```sh
   ssh ios 'cat > /usr/lib/TweakInject/DKProbe.dylib' < src/DKProbe.dylib
   ssh ios 'chmod 755 /usr/lib/TweakInject/DKProbe.dylib'
   ssh ios 'killall ProductName; uiopen --bundleid com.survivor.acecn'
   ```
   `DKProbe.plist` = Filter `com.survivor.acecn`，同目录，644。
4. 进游戏：公告/「我已阅读并同意」→「开始游戏」→ 登录 → 战役页「开始」(197,630)

## 版本号

- `pkg/DEBIAN/control` 的 `Version:` 与 `src/DKUI.m` 面板标题（`战机助手 vX.Y`）一起改
- `sh tools/build_deb.sh` → `dist/com.minis.dkzj_<ver>_iphoneos-arm64e.deb`

## 发版

- GitHub Release：tag `vX.Y`，资产 = dist 里的 deb
- 同步 `dist/`、`pkg/` 的 dylib（与 `src/` 编译产物一致，md5 对上）

## 约束（踩过的坑）

- 改动 hook 后先确认 `AUTO install done` 一类日志/行为；不要一次改多个变量
- 别在 hook 里调 il2cpp 元数据 API；别直接调共享 thunk 的 `GetPlayer`
- 不要把 `get_IsInvincible` 写死返 1（锁移动）
- 设备进后台会挂起/被杀 → 每次操作跟 launch_app 同一条命令
