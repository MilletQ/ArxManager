# ArxManager

**[下载 EXE / Download](https://github.com/MilletQ/ArxManager/releases/latest/download/ArxManager-Setup.exe)** · [更新日志 / Changelog](CHANGELOG.md) · [所有版本 / Releases](https://github.com/MilletQ/ArxManager/releases) · [构建日志 / Actions](https://github.com/MilletQ/ArxManager/actions/workflows/release.yml)

[中文](#中文) · [English](#english) · [MIT](LICENSE)

## 中文

ArxManager 是供 Windows x64 上的 AutoCAD 2020–2027 开发者使用的原生 ObjectARX 插件管理器。选中一次编译输出的 `.arx`，就可以保持图纸打开，反复生成并测试。管理器从副本加载，Visual Studio 可以继续写入原始输出文件。

### 安装与使用

1. 保存工作并关闭 AutoCAD。从 [Releases](https://github.com/MilletQ/ArxManager/releases) 下载 `ArxManager-Setup.exe`，运行并选择“安装或更新”。安装器需要管理员权限，当前版本未签名。
2. 打开 AutoCAD 和一张测试图纸，在 **ArxManager → 载入 ARX 插件** 中选择与当前 AutoCAD 年份匹配的 `.arx`。仅选择自己信任的独立编译目录。
3. 载入成功后，照常使用插件的按钮或命令。重新生成 ARX 后，等 AutoCAD 空闲、文件稳定并显示“已加载”，再点击同一按钮。切换过程通常需要至少两次轮询。命令仍在运行、文件仍在写入或插件锁定时会等待。
4. 下次启动同一年份的 AutoCAD 并打开图纸后，管理器会恢复上次成功载入的插件。在 **ArxManager → 管理插件** 选中插件，点击“卸载”即可停止监视和下次恢复。“移除”用于删除已卸载的历史记录。
5. 要卸载管理器本身，关闭 AutoCAD，再次运行同一个 EXE 并选择“卸载 ArxManager”。安装器保留个人插件记录。

管理器跟随 AutoCAD 的产品语言。中文环境使用简体中文，其他环境使用英文。安装器跟随 Windows 显示语言。

### 试一试显示测试

配置好下文的开发环境，打开 [ArxManager.sln](ArxManager.sln)，选择 `Debug | x64`，按 `Ctrl + Shift + B`。以 AutoCAD 2020 为例，载入 `out\Debug\ShowTest\2020\ShowTest.arx`，点击 **ShowTest → 显示测试**，弹窗显示 `test1`。把 [ShowTest.cpp](sample/ShowTest.cpp) 中的 `test1` 改成 `test2`，再次按 `Ctrl + Shift + B`，等待重载完成后点击同一按钮。此时应看到 `test2`。示例包含自己注册和卸载的双语功能区。

### 使用边界

- 安装包按 AutoCAD 年份加载对应的管理器。要在 AutoCAD 2027 中使用旧版 ARX 插件，请先用 ObjectARX 2027 SDK 重新编译该插件。详见 [Autodesk 2027 迁移说明](https://help.autodesk.com/view/OARX/2027/ENU/?guid=GUID-4DA730AB-7A47-4663-838B-21E71438D6C8)。
- 每个插件使用独立输出目录。管理器会复制同目录资源、DLL 和子目录，跳过其他 ARX、点号开头的项目、重解析点和部分中间文件。上限为 4096 个文件、512 MiB。仅 ARX 本身的时间或大小变化触发监视，单独更新资源请手动重载。显示的时间取自副本文件的最后修改时间。
- 插件须支持运行时卸载。插件应自行注销命令、菜单、事件，关闭窗口和后台任务。管理器检查文档状态、模块锁和可识别的窗口，无法识别所有异步任务。插件可用 ObjectARX 的模块忙碌标志保护后台操作。请先用测试图纸验证。
- 从 ARX 自行加载的功能区会随插件运行。仅在原安装包中声明的按钮、注册表项和其他依赖仍需由插件提供。管理器不会为任意命令自动生成按钮，也不会接管已由其他方式加载的同名组件。无需复制插件到 AutoCAD 安装目录。
- 新版加载失败时会尝试恢复原副本。失败后请查看命令行或面板日志，修复后手动重载或重新生成。勾选“重载后执行上次命令”会再次启动该插件上次成功执行的命令，可能修改当前图纸。此选项仅在当前会话生效。

### 路径与安全

管理器安装到 `%ProgramFiles%\Autodesk\ApplicationPlugins\ArxManager.bundle`。历史记录保存在 `%LOCALAPPDATA%\ArxManager\<年份>\plugins.txt`。每次载入时，在所选 ARX 所在目录的 `.ArxManager\{GUID}\` 下创建临时副本。请使用可写的独立开发目录，打包或发布时排除 `.ArxManager`。

首次加载或恢复插件时，如果当前配置尚未信任该目录及其子目录，管理器会显示完整路径供你确认。选择“是”会将 `所选目录\...` 追加到 [TRUSTEDPATHS](https://help.autodesk.com/cloudhelp/2023/CHS/AutoCAD-Core/files/GUID-2FB4611D-F141-48D5-9B6E-460EB59351AF.htm)。该目录及子目录中的其他可执行文件也会受信任，请只确认来源可靠的专用目录。选择“否”或设置被锁定时，AutoCAD 仍可能提示或拒绝加载。管理器不修改 `SECURELOAD`。如需撤销，请在 AutoCAD 的“选项 → 文件 → 受信任的位置”中移除对应条目。

## English

ArxManager is a native ObjectARX development tool for AutoCAD 2020–2027 on 64-bit Windows. It loads a private copy of each plugin and its resources so the original build output stays writable.

1. Save your work and exit AutoCAD. Download `ArxManager-Setup.exe` from [Releases](https://github.com/MilletQ/ArxManager/releases) and choose **Install or update**. The installer is unsigned and requires administrator privileges. Run the same EXE again to uninstall.
2. Open a test drawing. Choose **ArxManager → Load ARX** and select a trusted native plugin built for your AutoCAD release. Use a dedicated output folder for each plugin.
3. Rebuild the ARX. Wait for the files to settle and AutoCAD to become idle, then run the same plugin command or click its button again. If a new build fails to load, ArxManager tries to restore the previous copy.
4. Successfully loaded plugins are restored after a drawing opens in the same AutoCAD release. Choose **Manage Plugins → Unload** to stop watching and disable startup restore. **Forget** removes a history entry. Uninstalling the manager keeps your history.
5. For a working example, build [ShowTest](sample/ShowTest.cpp), load its ARX and click **ShowTest → Show Test**. Change `test1` to `test2`, rebuild and click again after reload.

The installer includes a separate manager for each AutoCAD release. Rebuild older ARX plugins with the ObjectARX 2027 SDK before loading them in AutoCAD 2027. See [Autodesk's migration notes](https://help.autodesk.com/view/OARX/2027/ENU/?guid=GUID-4DA730AB-7A47-4663-838B-21E71438D6C8).

The ribbon and panel use the AutoCAD product language, with Simplified Chinese for Chinese locales and English otherwise. Setup follows Windows. Plugin commands and menus come from the plugin itself. Dependencies and registration performed only by a third-party installer are outside this loader's scope. Each plugin must safely release commands, UI, hooks and asynchronous work during unload. Automatic command replay is opt-in per session and may change drawings.

The build directory is copied recursively, excluding other ARX files, dot files, reparse points and selected intermediate files. The limit is 4096 files and 512 MiB. Changes to the ARX timestamp or size trigger a reload. Use manual reload for resource-only edits.

ArxManager keeps history under `%LOCALAPPDATA%\ArxManager\<year>\plugins.txt` and creates each copy under `.ArxManager\{GUID}\` beside the selected ARX. Use a dedicated writable folder and exclude `.ArxManager` from release packages.

When loading or restoring a plugin, ArxManager asks before adding its folder and subfolders to `TRUSTEDPATHS`. Other executable files there will also be trusted. Approve only dedicated development folders you control. If you decline or the setting is locked, AutoCAD may prompt or reject unsigned modules under its [secure loading policy](https://help.autodesk.com/cloudhelp/2020/ENU/AutoCAD-Core/files/GUID-541566C6-2738-49DD-87C3-C1490E924A02.htm). ArxManager leaves `SECURELOAD` unchanged. To revoke trust, remove the entry in **Options → Files → Trusted Locations**.

## 命令 / Commands

| 命令 | 作用 | Action |
| --- | --- | --- |
| `ARXMANAGER` | 打开可停靠面板 | Open the dockable panel |
| `AMLOAD` | 选择并加载 | Browse and load |
| `-AMLOAD` | 输入完整路径 | Load by absolute path |
| `AMLIST` | 列出状态，星号标记当前项 | List plugins and mark the selection |
| `AMRELOAD` | 重载当前项 | Reload selection |
| `AMUNLOAD` | 卸载并停止恢复 | Unload and disable restore |
| `AMAGAIN` | 重新执行当前插件上次命令 | Repeat the last command of the selected plugin |

## 构建 / Build

安装 Visual Studio 的桌面 C++ 开发工具、MSVC v143（14.44）、对应的 MFC、Windows SDK 和 PowerShell 7。将单独取得的 ObjectARX SDK 放到 `.sdk\2020` 至 `.sdk\2027`，每个目录下直接包含 `inc`、`inc-x64` 和 `lib-x64`。也支持 `2027-R26.0` 这样的目录名。

在 Visual Studio 中打开 [ArxManager.sln](ArxManager.sln)。默认目标是 AutoCAD 2020，只调试一个年份时只需对应的 SDK。也可以单独右键生成 `ShowTest`。

| 配置 / Configuration | 生成内容 / Build outputs |
| --- | --- |
| `Debug \| x64` | `out\Debug\<年>\ArxManager.arx` 和 `out\Debug\ShowTest\<年>\ShowTest.arx` |
| `Release \| x64` | 八版管理器、当前年份示例、`out\ArxManager-Setup.exe` 和 `obj\tests\Release\ManagerTests.exe` |

Open [ArxManager.sln](ArxManager.sln) in Visual Studio with MSVC v143 (14.44), matching MFC, Windows SDK and PowerShell 7 installed. Place each matching ObjectARX SDK in `.sdk\<year>` or `.sdk\<year>-R<series>`. Debug builds ArxManager and ShowTest for one year (2020 by default). Release builds the installer and test executable as well, and requires all eight SDKs. Run the tests separately using the script below.

如需切换年份或使用其他 SDK 父目录，可在本地创建 `.sdk\Local.props`，修改后重新加载解决方案。此文件不进入版本库。Optional local overrides in `.sdk\Local.props` apply after reloading the solution.

```xml
<Project xmlns="http://schemas.microsoft.com/developer/msbuild/2003">
  <PropertyGroup>
    <AcadYear>2027</AcadYear>
    <ObjectArxSdkDir>C:\ObjectARX</ObjectArxSdkDir>
  </PropertyGroup>
</Project>
```

命令行构建可在 x64 Developer PowerShell 中执行。For command-line builds, use x64 Developer PowerShell.

```powershell
msbuild .\ArxManager.sln /p:Configuration=Debug /p:Platform=x64 /p:AcadYear=2027 /p:PlatformToolset=v143

# 生成独立 EXE 需要全部八个版本的 SDK。
msbuild .\ArxManager.sln /p:Configuration=Release /p:Platform=x64 /p:PlatformToolset=v143
.\tests\Run.ps1
```

单独生成管理器时可向 `ArxManager.vcxproj` 传入 `/p:ObjectArxRoot=...`。示例脚本 `sample\Build.ps1` 接受 `-Year` 和 `-ObjectArxRoot`，打包脚本 `setup\Build.ps1` 接受 `-SdkDir` 指定 SDK 父目录。

The tests use the actual installer payload in a temporary directory and native fixture DLLs in a simulated host. They cover version switching, file locks, rollback, restore and unloading. They do not validate the AutoCAD desktop UI. The SDK and AutoCAD are separate products and are not included.

## 自动发布 / Releases

在 [GitHub Actions](https://github.com/MilletQ/ArxManager/actions/workflows/release.yml) 选择 **Run workflow** 可单独构建并测试，在运行页面下载 `ArxManager-Windows-x64`。手动运行和普通分支推送均不会创建 Release。

发布前在 [CHANGELOG.md](CHANGELOG.md) 添加以 `## v版本号` 开头的中英文更新记录。发布页会提取同名版本的内容，缺少对应记录时使用 GitHub 自动生成的说明。从要发布的提交创建并推送新标签。例如，以下命令发布预览版。正式版使用 `v1.2.3` 这样的标签。

```sh
git tag v1.2.3-beta.1
git push origin v1.2.3-beta.1
```

工作流在 Windows 上构建八个版本并运行测试。通过后会把 `ArxManager-Setup.exe` 和 `.sha256` 校验文件发布到对应版本。插件包中的 `AppVersion` 取标签的三段数字。云端从[固定提交的第三方 ObjectARX SDK 镜像](https://github.com/HexTTX/ObjectARX-SDK/tree/57bc56a5c9c1b6c8b77f3de8eac8c361d392a9ef)获取 2020–2026 的头文件和 x64 库，从 [Autodesk](https://aps.autodesk.com/developer/overview/autocad-objectarx-sdk-downloads) 下载 2027 SDK 并校验 SHA-256 后提取所需文件。

Run the workflow manually for a build artifact only. Pushing a new version tag publishes the tested EXE and SHA-256 checksum. Use `v1.2.3` for a release or `v1.2.3-beta.1` for a prerelease. Add a matching heading such as `## v1.2.3` in [CHANGELOG.md](CHANGELOG.md) for custom release notes. The numeric part sets the bundle's `AppVersion`. CI uses the pinned SDK mirror for 2020–2026 and verifies the SHA-256 checksum of Autodesk's 2027 SDK before extraction.
