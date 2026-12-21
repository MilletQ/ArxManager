#include <afxwin.h>
#include <commctrl.h>
#include <shlobj.h>
#include "rxregsvc.h"
#include "PAL/api/AcLocale.h"
#include "aced.h"
#include "acedads.h"
#include "adscodes.h"
#include "acutads.h"
#include "acutmem.h"
#include "acdocman.h"
#include "dbapserv.h"
#include "core_rxmfcapi.h"
#include "Panel.h"
#include <algorithm>
#include <memory>
#include <set>

namespace arxm {
namespace {
constexpr auto group = L"ARXMANAGER_DEV";
std::unique_ptr<Manager> manager;
bool working = false;
bool modal = false;
HWND clockWindow = nullptr;
bool ribbonPending = true;
fs::path loadedMenu;

HMODULE owner(const AcEdCommand* command) {
    if (!command || !command->functionAddr()) return nullptr;
    HMODULE module = nullptr;
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
        reinterpret_cast<LPCWSTR>(command->functionAddr()), &module);
    return module;
}

BOOL CALLBACK otherWindow(HWND window, LPARAM module) {
    if (!IsWindowVisible(window)) return TRUE;
    return GetWindowLongPtrW(window, GWLP_HINSTANCE) != module &&
           GetClassLongPtrW(window, GCLP_HMODULE) != static_cast<ULONG_PTR>(module);
}

class AutoCAD : public Host, public AcEditorReactor {
public:
    void log(const wstring& message) override {
        acutPrintf(L"\n[ArxManager] %ls", message.c_str());
        logLine(message);
    }

    void prepareFolder(const fs::path& directory) override {
        resbuf value{};
        if (acedGetVar(L"TRUSTEDPATHS", &value) != RTNORM || value.restype != RTSTR) return;
        wstring paths = value.resval.rstring ? value.resval.rstring : L"";
        acutDelString(value.resval.rstring);
        if (!appendTrustedFolder(paths, directory)) return;

        // 历史记录也会触发加载，未经确认不能扩大当前配置的信任范围。
        const auto prompt = tr(L"将此插件目录及其子目录添加到 AutoCAD 受信任位置？\n\n",
                               L"Add this plugin folder and its subfolders to AutoCAD trusted locations?\n\n") +
            directory.wstring() + tr(L"\n\n目录中的其他可执行文件也会受信任。仅确认你信任的开发目录。",
                                     L"\n\nOther executable files there will also be trusted. Only approve a trusted development folder.");
        if (MessageBoxW(adsw_acadMainWnd(), prompt.c_str(), L"ArxManager",
                        MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2) != IDYES) return;
        value.resval.rstring = paths.data();
        if (acedSetVar(L"TRUSTEDPATHS", &value) != RTNORM)
            log(tr(L"无法添加受信任位置，将沿用 AutoCAD 的加载检查。",
                   L"Could not add the trusted location. AutoCAD load checks still apply."));
    }

    bool present(const fs::path& path) override {
        return GetModuleHandleW(path.c_str()) != nullptr;
    }

    wstring busyReason(const fs::path& path) override {
        if (acrxDynamicLinker->isApplicationLocked(path.c_str())) return tr(L"模块锁定", L"Module locked");
        if (acrxDynamicLinker->isAppBusy(path.c_str())) return tr(L"插件忙", L"Plugin busy");
        auto handle = reinterpret_cast<LPARAM>(GetModuleHandleW(path.c_str()));
        if (handle && adsw_acadMainWnd() && !EnumThreadWindows(GetCurrentThreadId(), otherWindow, handle))
            return tr(L"请关闭插件窗口", L"Close plugin windows");
        return {};
    }

    bool load(const fs::path& path) override {
        if (!acrxDynamicLinker->loadModule(path.c_str(), true, true)) {
            log(tr(L"AutoCAD 拒绝加载，请核对版本、依赖和受信任路径 ", L"Load failed. Check version, dependencies and trusted paths: ") + path.wstring());
            return false;
        }
        auto handle = GetModuleHandleW(path.c_str());
        if (!handle) return false;
        std::unique_ptr<AcEdCommandIterator> it(acedRegCmds->iterator());
        std::set<wstring> names;
        for (; it && !it->done(); it->next())
            if (owner(it->command()) == handle) names.emplace(it->command()->globalName());
        log(path.filename().wstring() + tr(L" · 已识别命令 ", L" · Commands found: ") + std::to_wstring(names.size()));
        return true;
    }

    bool unload(const fs::path& path) override {
        if (!acrxDynamicLinker->unloadModule(path.c_str(), true)) return false;
        log(path.filename().wstring() + tr(L" · 已请求卸载", L" · Unload requested"));
        return true;
    }

    bool run(const fs::path& path, const wstring& command) override {
        if (!curDoc() || command.find_first_of(L" \t\r\n;\\\"") != wstring::npos) return false;
        auto handle = GetModuleHandleW(path.c_str());
        if (!handle || owner(acedRegCmds->lookupGlobalCmd(command.c_str())) != handle) return false;
        return acDocManager->sendStringToExecute(curDoc(), (L"_" + command + L"\n").c_str(),
            false, false, true) == Acad::eOk;
    }

    void commandEnded(const ACHAR* name) override {
        if (!manager || working || !name) return;
        const auto* cmd = acedRegCmds->lookupGlobalCmd(name);
        auto handle = owner(cmd);
        if (!handle) return;
        for (auto& p : manager->items) {
            if (p.active.empty() || GetModuleHandleW(p.active.c_str()) != handle) continue;
            auto& recent = p.recent;
            recent.erase(std::remove(recent.begin(), recent.end(), cmd->globalName()), recent.end());
            recent.insert(recent.begin(), cmd->globalName());
            if (recent.size() > 8) recent.pop_back();
            refreshPanel(*manager);
            break;
        }
    }
} host;

bool ready(bool fromCommand) {
    auto doc = curDoc();
    if (modal || !doc || doc != acDocManager->mdiActiveDocument()) return false;
    auto frame = adsw_acadMainWnd();
    if (frame && !IsWindowEnabled(frame)) return false;
    std::unique_ptr<AcApDocumentIterator> it(acDocManager->newAcApDocumentIterator());
    if (!it) return false;
    for (; !it->done(); it->step()) {
        auto other = it->document();
        if (fromCommand && other == doc) continue;
        if (!other->isQuiescent()) return false;
    }
    if (fromCommand) return true;
    resbuf value{};
    return acedGetVar(L"CMDACTIVE", &value) == RTNORM && value.resval.rint == 0 &&
           acDocManager->inputPending(doc) == 0;
}

void onModal(bool active) { modal = active; }

void ensureRibbon() {
    // 部分宿主已加载 ARX，却没有注册安装包中的局部菜单。
    if (acedIsMenuGroupLoaded(L"ARXMANAGER")) return;
    auto self = owner(acedRegCmds->lookupGlobalCmd(L"ARXMANAGER"));
    wchar_t path[32768];
    DWORD length = self ? GetModuleFileNameW(self, path, _countof(path)) : 0;
    if (!length || length >= _countof(path)) return;
    auto contents = fs::path(path).parent_path().parent_path();
    if (_wcsicmp(contents.filename().c_str(), L"Contents") != 0) return;
    auto file = contents / tr(L"ArxManager.zh.cuix", L"ArxManager.en.cuix");
    // 优先使用 AutoCAD 已复制的用户菜单，让 MNR 缓存写入可写的 Support 目录。
    const ACHAR* root = nullptr;
    if (acdbHostApplicationServices()->getRoamableRootFolder(root) == Acad::eOk && root && *root) {
        auto copy = fs::path(root) / L"Support" / file.filename();
        std::error_code ec;
        if (fs::is_regular_file(copy, ec)) file = copy;
    }
    if (acedLoadPartialMenu(file.c_str())) {
        loadedMenu = file;
        logLine(tr(L"已补载 ArxManager 功能区菜单", L"Loaded the missing ArxManager ribbon menu."));
    } else {
        host.log(tr(L"功能区加载失败，输入 ARXMANAGER 可打开面板。", L"Ribbon unavailable. Type ARXMANAGER to open the panel."));
    }
}

void pollPlugins() {
    if (!manager || working || modal || (!ribbonPending && manager->items.empty())) return;
    invoke([](Manager& m) {
        bool idle = ready(false);
        if (idle && ribbonPending) {
            ribbonPending = false;
            ensureRibbon();
        }
        if (!m.items.empty()) m.poll(GetTickCount64(), idle);
    });
}

LRESULT CALLBACK onClock(HWND window, UINT message, WPARAM wp, LPARAM lp, UINT_PTR id, DWORD_PTR) {
    if (message == WM_TIMER && wp == id) {
        pollPlugins();
        return 0;
    }
    return DefSubclassProc(window, message, wp, lp);
}

void command(Action action) {
    invoke([&](Manager& m) {
        if (auto p = m.current()) m.request(*p, action, ready(true));
        else host.log(tr(L"请先用 AMLOAD 选择插件", L"Choose a plugin with AMLOAD first"));
    });
}

void loadPath() {
    invoke([](Manager& m) {
        AcString value;
        if (acedGetString(1, tr(L"\nARX 文件完整路径: ", L"\nFull ARX file path: "), value) != RTNORM) return;
        wstring path(value.kwszPtr());
        if (path.size() >= 2 && path.front() == L'"' && path.back() == L'"')
            path = path.substr(1, path.size() - 2);
        m.add(path);
        m.save();
        m.request(*m.current(), Action::Load, ready(true));
    });
}

void list() {
    invoke([](Manager& m) {
        for (auto& p : m.items)
            host.log((&p == m.current() ? L"* " : L"  ") + p.source.wstring() + L" · " +
                     p.status + L" " + p.buildTime);
    });
}

struct Command { const wchar_t* name; AcRxFunctionPtr func; };
const Command commands[] = {
    {L"ARXMANAGER", [] { invoke(showPanel); }},
    {L"AMLOAD", [] { invoke(addFromDialog); }},
    {L"-AMLOAD", loadPath},
    {L"AMRELOAD", [] { command(Action::Reload); }},
    {L"AMUNLOAD", [] { command(Action::Unload); }},
    {L"AMAGAIN", [] { command(Action::Again); }},
    {L"AMLIST", list}
};

void shutdown() {
    working = true;
    if (clockWindow) {
        KillTimer(clockWindow, 1);
        RemoveWindowSubclass(clockWindow, onClock, 1);
        DestroyWindow(clockWindow);
        clockWindow = nullptr;
    }
    acedRemoveOnModal(onModal);
    acedEditor->removeReactor(&host);
    if (!loadedMenu.empty()) acedUnloadPartialMenu(loadedMenu.c_str());
    loadedMenu.clear();
    acedRegCmds->removeGroup(group);
    closePanel();
    manager.reset();
}

bool start(void* app) {
    auto locale = acrxProductLocale();
    chinese = locale.isValid() && _wcsicmp(locale.iso2LangName(), L"zh") == 0;
    wchar_t folder[MAX_PATH];
    if (FAILED(SHGetFolderPathW(nullptr, CSIDL_LOCAL_APPDATA, nullptr, 0, folder))) return false;
    manager = std::make_unique<Manager>(host, fs::path(folder) / "ArxManager" / std::to_wstring(ACAD_YEAR));
    acrxDynamicLinker->registerAppMDIAware(app);
    for (auto& c : commands) {
        if (acedRegCmds->addCommand(group, c.name, c.name, ACRX_CMD_MODAL, c.func) != Acad::eOk) {
            acedRegCmds->removeGroup(group);
            manager.reset();
            return false;
        }
    }
    acedEditor->addReactor(&host);
    // 由主线程的窗口消息驱动轮询。AutoCAD 遍历空闲回调时卸载插件会留下失效的回调地址。
    clockWindow = CreateWindowW(L"STATIC", L"", 0, 0, 0, 0, 0, HWND_MESSAGE, nullptr, nullptr, nullptr);
    if (!clockWindow || !SetWindowSubclass(clockWindow, onClock, 1, 0) ||
        !SetTimer(clockWindow, 1, 250, nullptr) || !acedRegisterOnModal(onModal)) {
        shutdown();
        return false;
    }
    working = false;
    acrxDynamicLinker->unlockApplication(app);
    host.log(tr(L"输入 ARXMANAGER 打开面板，AMLOAD 选择插件，AMRELOAD 重载", L"ARXMANAGER opens the panel. AMLOAD loads a plugin. AMRELOAD reloads it."));
    return true;
}
}

void invoke(const std::function<void(Manager&)>& action) {
    if (!manager || working) return;
    working = true;
    try {
        action(*manager);
        refreshPanel(*manager);
    } catch (const std::exception&) {
        host.log(tr(L"操作失败，请检查 ARX 路径、输出目录和文件权限", L"Check the ARX path, output directory and file permissions."));
    }
    working = false;
}
}

extern "C" __declspec(dllexport) AcRx::AppRetCode acrxEntryPoint(AcRx::AppMsgCode msg, void* app) {
    try {
        if (msg == AcRx::kInitAppMsg && !arxm::start(app)) return AcRx::kRetError;
        if (msg == AcRx::kLoadDwgMsg) arxm::ribbonPending = true;
        if (msg == AcRx::kUnloadAppMsg) arxm::shutdown();
        return AcRx::kRetOK;
    } catch (...) {
        return AcRx::kRetError;
    }
}
