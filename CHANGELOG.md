# 更新日志 / Changelog

## 待发布 / Unreleased

- 热重载副本保存在所选 ARX 旁的 `.ArxManager` 文件夹。首次确认后，同一开发目录及子目录可重复加载，保留原有信任设置。
- Hot reload now uses a `.ArxManager` folder next to the selected ARX. Approve a development folder and its subfolders once per AutoCAD profile. Existing trusted locations are preserved.
- 修复自动重载使用空闲回调的插件时，AutoCAD 可能异常退出的问题。
- Fixed a possible AutoCAD crash when automatically reloading a plugin that registers an idle callback.
- 修复部分 AutoCAD 启动后未显示 ArxManager 选项卡的问题。打开图纸后，管理器会在空闲时补载缺失的功能区菜单。
- Fixed a missing ArxManager tab on startup in some AutoCAD installations. The manager loads the ribbon menu if needed when AutoCAD becomes idle after opening a drawing.

## v0.1.2

### 中文

新增 AutoCAD 2025、2026 和 2027 支持。一个 Windows x64 安装包覆盖 AutoCAD 2020–2027，按年份加载对应的原生 ARX 和中英文功能区。

- 保存图纸并关闭 AutoCAD，运行 `ArxManager-Setup.exe`，选择“安装或更新”。可直接从旧版升级，保留各年份的插件记录。安装包未签名，需要管理员权限。
- AutoCAD 2027 使用新的 ObjectARX 接口。要载入旧版插件，请先用 ObjectARX 2027 SDK 重新编译插件。ShowTest 示例也可按 2025、2026 或 2027 年份构建。

**验证范围**　八个版本已编译通过，宿主外测试覆盖安装、模拟旧版升级、卸载、热重载、回退和重启恢复。桌面版 AutoCAD 中的功能区交互、连续热重载和重启恢复尚未完成实机验收。

### English

Added AutoCAD 2025, 2026 and 2027. One Windows x64 installer covers AutoCAD 2020–2027 with a native ARX for each release and a bilingual ribbon.

- Save your drawings, close AutoCAD and choose **Install or update** in `ArxManager-Setup.exe`. Updating keeps your plugin history for each year. The unsigned installer requires administrator privileges.
- Rebuild older plugins with the ObjectARX 2027 SDK before loading them in AutoCAD 2027. The ShowTest sample also builds for 2025, 2026 and 2027.

**Validation**　All eight builds passed. Standalone tests cover installation, a simulated upgrade from the previous version, removal, hot reload, rollback and startup restore. Ribbon interaction, repeated reloads and startup restore still need end-to-end testing in desktop AutoCAD.

## v0.1.1

### 中文

适用于 Windows x64 上的 AutoCAD 2020–2024。请保存图纸并关闭 AutoCAD，运行 `ArxManager-Setup.exe` 安装或更新。安装程序需要管理员权限，当前版本未签名。

- 新增完整的 Visual Studio 解决方案，包含管理器、ShowTest 示例、安装程序和测试工程。
- 新增 GitHub Actions 自动构建和测试。发布时同时提供独立 EXE、SHA-256 校验文件和构建日志。
- 安装包内的插件版本号跟随发布标签，便于核对已安装版本。

**验证范围**　已通过五个版本的编译和宿主外测试，覆盖安装文件部署、热重载、回退及启动恢复。尚未在桌面版 AutoCAD 中完成选项卡、按钮、连续热重载和重启恢复的端到端验收。请先用测试图纸和支持安全卸载的插件验证。

### English

For AutoCAD 2020–2024 on Windows x64. Save your drawings, close AutoCAD and run `ArxManager-Setup.exe` to install or update. The unsigned installer requires administrator privileges.

- Added a Visual Studio solution for the manager, ShowTest sample, installer and tests.
- Automated builds and tests on GitHub Actions. Releases include the standalone EXE, SHA-256 checksum and a link to the build log.
- The AutoCAD bundle version now follows the release tag.

**Validation**　All five builds and standalone tests passed. Desktop AutoCAD ribbon interaction, repeated reloads and startup restore still need end-to-end validation. Start with a test drawing and a plugin that supports safe unloading.

## v0.1.0

首个开发预览版，支持副本加载、自动热重载、失败回退、启动恢复和中英文管理面板。

Initial developer preview with shadow copies, automatic reload, rollback, startup restore and a bilingual management panel.
