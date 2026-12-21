# 更新日志 / Changelog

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
