#include <afxwin.h>
#include <shlobj.h>
#include "rxregsvc.h"
#include "PAL/api/AcLocale.h"
#include "aced.h"
#include "acedads.h"
#include "adscodes.h"
#include "acutads.h"
#include "acdocman.h"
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

void onIdle() {
    static ULONGLONG last = 0;
    auto now = GetTickCount64();
    if (!manager || working || modal || now - last < 230 || manager->items.empty()) return;
    last = now;
    invoke([&](Manager& m) { m.poll(now, ready(false)); });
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
    acedRemoveOnIdleWinMsg(onIdle);
    acedRemoveOnModal(onModal);
    acedEditor->removeReactor(&host);
    acedRegCmds->removeGroup(group);
    if (clockWindow) DestroyWindow(clockWindow);
    clockWindow = nullptr;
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
    // 消息窗口仅唤醒消息循环，所有自动操作都在 AutoCAD 的空闲回调中执行。
    clockWindow = CreateWindowW(L"STATIC", L"", 0, 0, 0, 0, 0, HWND_MESSAGE, nullptr, nullptr, nullptr);
    if (!clockWindow || !SetTimer(clockWindow, 1, 250, nullptr) ||
        !acedRegisterOnModal(onModal) || !acedRegisterOnIdleWinMsg(onIdle)) {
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
        if (msg == AcRx::kUnloadAppMsg) arxm::shutdown();
        return AcRx::kRetOK;
    } catch (...) {
        return AcRx::kRetError;
    }
}
