# ArxManager

[中文](#中文) · [English](#english) · [下载 EXE / Download](https://github.com/MilletQ/ArxManager/releases) · [MIT](LICENSE)

## 中文

ArxManager 是供 Windows x64 上的 AutoCAD 2020–2024 开发者使用的原生 ObjectARX 插件管理器。选中一次编译输出的 `.arx`，就可以保持图纸打开，反复生成并测试。管理器从副本加载，Visual Studio 可以继续写入原始输出文件。

### 安装与使用

1. 保存工作并关闭 AutoCAD。下载 [ArxManager-Setup.exe](https://github.com/MilletQ/ArxManager/releases/download/v0.1.0/ArxManager-Setup.exe)，运行并选择“安装或更新”。安装器需要管理员权限，当前版本未签名。
2. 打开 AutoCAD 和一张测试图纸，在 **ArxManager → 载入 ARX 插件** 中选择与当前 AutoCAD 年份匹配的 `.arx`。仅选择自己信任的独立编译目录。
3. 载入成功后，照常使用插件的按钮或命令。重新生成 ARX 后，等 AutoCAD 空闲、文件稳定并显示“已加载”，再点击同一按钮。切换过程通常需要至少两次轮询。命令仍在运行、文件仍在写入或插件锁定时会等待。
4. 下次启动同一年份的 AutoCAD 并打开图纸后，管理器会恢复上次成功载入的插件。在 **ArxManager → 管理插件** 选中插件，点击“卸载”即可停止监视和下次恢复。“移除”用于删除已卸载的历史记录。
5. 要卸载管理器本身，关闭 AutoCAD，再次运行同一个 EXE 并选择“卸载 ArxManager”。安装器保留个人插件记录。

管理器跟随 AutoCAD 的产品语言。中文环境使用简体中文，其他环境使用英文。安装器跟随 Windows 显示语言。

### 试一试显示测试

在下文的开发环境里执行 `.\sample\Build.ps1 -Year 2020`。载入 `out\ShowTest\2020\ShowTest.arx`，点击 **ShowTest → 显示测试**，弹窗显示 `test1`。把 [ShowTest.cpp](sample/ShowTest.cpp) 中的 `test1` 改成 `test2`，再次执行相同的构建命令，等待重载完成后点击同一按钮。此时应看到 `test2`。示例包含自己注册和卸载的双语功能区。

### 使用边界

- 每个插件使用独立输出目录。管理器会复制同目录资源、DLL 和子目录，跳过其他 ARX、点号开头的项目、重解析点和部分中间文件。上限为 4096 个文件、512 MiB。仅 ARX 本身的时间或大小变化触发监视，单独更新资源请手动重载。显示的时间取自副本文件的最后修改时间。
- 插件须支持运行时卸载。插件应自行注销命令、菜单、事件，关闭窗口和后台任务。管理器检查文档状态、模块锁和可识别的窗口，无法识别所有异步任务。插件可用 ObjectARX 的模块忙碌标志保护后台操作。请先用测试图纸验证。
- 从 ARX 自行加载的功能区会随插件运行。仅在原安装包中声明的按钮、注册表项和其他依赖仍需由插件提供。管理器不会为任意命令自动生成按钮，也不会接管已由其他方式加载的同名组件。无需复制插件到 AutoCAD 安装目录。
- 新版加载失败时会尝试恢复原副本。失败后请查看命令行或面板日志，修复后手动重载或重新生成。勾选“重载后执行上次命令”会再次启动该插件上次成功执行的命令，可能修改当前图纸。此选项仅在当前会话生效。

### 路径与安全

安装到 `%ProgramFiles%\Autodesk\ApplicationPlugins\ArxManager.bundle`。历史记录和副本位于 `%LOCALAPPDATA%\ArxManager\<年份>\` 下的 `plugins.txt` 和 `Shadow`。管理器不改动 `SECURELOAD` 和 `TRUSTEDPATHS`。

首次载入或每次生成新副本时，AutoCAD 可能要求批准或拒绝加载。查看命令行中的实际路径，遵守本机的代码信任策略。希望无人值守重载时，请先和管理员确认专用副本目录及其子目录能否受信任。该目录可由当前用户写入，信任它会扩大可执行代码的范围。不要信任整个临时目录或关闭安全加载。参阅 Autodesk 的 [SECURELOAD](https://help.autodesk.com/cloudhelp/2020/ENU/AutoCAD-Core/files/GUID-541566C6-2738-49DD-87C3-C1490E924A02.htm) 和 [TRUSTEDPATHS](https://help.autodesk.com/cloudhelp/2025/ENU/AutoCAD-LT/files/GUID-2FB4611D-F141-48D5-9B6E-460EB59351AF.htm)。

## English

ArxManager is a native ObjectARX development tool for AutoCAD 2020–2024 on 64-bit Windows. It loads a private copy of each plugin and its resources so the original build output stays writable.

1. Save your work and exit AutoCAD. Run [ArxManager-Setup.exe](https://github.com/MilletQ/ArxManager/releases/download/v0.1.0/ArxManager-Setup.exe) and choose **Install or update**. This preview is unsigned and requires administrator privileges. Run the same EXE again to uninstall.
2. Open a test drawing. Choose **ArxManager → Load ARX** and select a trusted native plugin built for your AutoCAD release. Use a dedicated output folder for each plugin.
3. Rebuild the ARX. Wait for the files to settle and AutoCAD to become idle, then run the same plugin command or click its button again. If a new build fails to load, ArxManager tries to restore the previous copy.
4. Successfully loaded plugins are restored after a drawing opens in the same AutoCAD release. Choose **Manage Plugins → Unload** to stop watching and disable startup restore. **Forget** removes a history entry. Uninstalling the manager keeps your history.
5. For a working example, build [ShowTest](sample/ShowTest.cpp), load its ARX and click **ShowTest → Show Test**. Change `test1` to `test2`, rebuild and click again after reload.

The ribbon and panel use the AutoCAD product language, with Simplified Chinese for Chinese locales and English otherwise. Setup follows Windows. Plugin commands and menus come from the plugin itself. Dependencies and registration performed only by a third-party installer are outside this loader's scope. Each plugin must safely release commands, UI, hooks and asynchronous work during unload. Automatic command replay is opt-in per session and may change drawings.

The build directory is copied recursively, excluding other ARX files, dot files, reparse points and selected intermediate files. The limit is 4096 files and 512 MiB. Changes to the ARX timestamp or size trigger a reload. Use manual reload for resource-only edits.

AutoCAD may prompt or reject unsigned modules under its [secure loading policy](https://help.autodesk.com/cloudhelp/2020/ENU/AutoCAD-Core/files/GUID-541566C6-2738-49DD-87C3-C1490E924A02.htm). ArxManager leaves these settings intact. The shadow copies are under `%LOCALAPPDATA%\ArxManager\<year>\Shadow`. Ask your administrator whether your policy allows trusting that specific writable directory and its subdirectories. Do not trust a general temp folder or disable secure loading.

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

使用 Visual Studio 的 x64 Developer PowerShell（PowerShell 7），安装 MSVC、MFC、Windows SDK 和匹配年份的 ObjectARX SDK。SDK 由开发者单独取得。

Use PowerShell 7 with the Visual Studio x64 developer environment, MSVC, MFC, Windows SDK and the matching ObjectARX SDKs. Place each SDK under `.sdk\2020` through `.sdk\2024`, with `inc`, `inc-x64` and `lib-x64` directly inside. For a single release, only that SDK is needed.

```powershell
msbuild .\ArxManager.vcxproj /p:Configuration=Release /p:Platform=x64 /p:AcadYear=2020
.\sample\Build.ps1 -Year 2020

# All five SDKs are required for the standalone EXE.
.\setup\Build.ps1
.\tests\Run.ps1
```

可另传 `/p:ObjectArxRoot=...` 或示例的 `-ObjectArxRoot` 指向单个 SDK。打包脚本接受 `-SdkDir` 指定 SDK 父目录。输出为 `out\ArxManager-Setup.exe`。

The tests use the actual installer payload in a temporary directory and native fixture DLLs in a simulated host. They cover version switching, file locks, rollback, restore and unloading. They do not validate the AutoCAD desktop UI. The SDK and AutoCAD are separate products and are not included.
