#include <windows.h>
#include <commctrl.h>
#include <shlobj.h>
#include <tlhelp32.h>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>

#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "user32.lib")
#pragma comment(linker, "\"/manifestdependency:type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")

namespace fs = std::filesystem;
constexpr auto title = L"ArxManager · AutoCAD 2020–2027";
constexpr const wchar_t* files[] = {
    L"PackageContents.xml", L"Contents/ArxManager.en.cuix", L"Contents/ArxManager.zh.cuix",
    L"Contents/2020/ArxManager.arx", L"Contents/2021/ArxManager.arx", L"Contents/2022/ArxManager.arx",
    L"Contents/2023/ArxManager.arx", L"Contents/2024/ArxManager.arx", L"Contents/2025/ArxManager.arx",
    L"Contents/2026/ArxManager.arx", L"Contents/2027/ArxManager.arx", L"LICENSE.txt"
};

const wchar_t* tr(const wchar_t* zh, const wchar_t* en) {
    return PRIMARYLANGID(GetUserDefaultUILanguage()) == LANG_CHINESE ? zh : en;
}

bool running() {
    HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snapshot == INVALID_HANDLE_VALUE) throw std::runtime_error("process list");
    PROCESSENTRY32W proc{sizeof(proc)};
    bool found = false;
    if (Process32FirstW(snapshot, &proc)) {
        do {
            found = !_wcsicmp(proc.szExeFile, L"acad.exe");
        } while (!found && Process32NextW(snapshot, &proc));
    }
    CloseHandle(snapshot);
    return found;
}

void extract(const fs::path& folder) {
    for (int i = 0; i < _countof(files); ++i) {
        auto file = folder / files[i];
        auto entry = FindResourceW(nullptr, MAKEINTRESOURCEW(101 + i), RT_RCDATA);
        if (!entry) throw std::runtime_error("resource");
        auto bytes = static_cast<const char*>(LockResource(LoadResource(nullptr, entry)));
        auto size = SizeofResource(nullptr, entry);
        if (!bytes || !size) throw std::runtime_error("empty resource");
        fs::create_directories(file.parent_path());
        std::ofstream out(file, std::ios::binary);
        out.exceptions(std::ios::failbit | std::ios::badbit);
        out.write(bytes, size);
        out.close();
    }
}

// 只移除清单内的已知文件，保留用户添加的内容。
void removeFiles(const fs::path& folder) {
    for (auto name : files) {
        auto path = folder / name;
        fs::remove(path);
        if (path.extension() == L".arx") RemoveDirectoryW(path.parent_path().c_str());
    }
    RemoveDirectoryW((folder / "Contents").c_str());
    RemoveDirectoryW(folder.c_str());
}

void deploy(const fs::path& dest, bool uninstall) {
    auto parent = dest.parent_path();
    auto staging = parent / (L"ArxManager.new-" + std::to_wstring(GetCurrentProcessId()));
    auto previous = parent / (L"ArxManager.old-" + std::to_wstring(GetCurrentProcessId()));
    bool installed = fs::exists(dest);
    if (installed) {
        if (!fs::exists(dest / L"PackageContents.xml") || !fs::exists(dest / files[3]))
            throw std::runtime_error("unknown directory");
        for (auto& item : fs::recursive_directory_iterator(dest)) {
            if (GetFileAttributesW(item.path().c_str()) & FILE_ATTRIBUTE_REPARSE_POINT)
                throw std::runtime_error("link");
        }
        if (GetFileAttributesW(dest.c_str()) & FILE_ATTRIBUTE_REPARSE_POINT)
            throw std::runtime_error("link");
    }
    if (uninstall) {
        if (installed) removeFiles(dest);
        return;
    }
    fs::create_directories(parent);
    if (!fs::create_directory(staging)) throw std::runtime_error("staging");
    try {
        extract(staging);
        if (installed) fs::rename(dest, previous);
        try {
            fs::rename(staging, dest);
        } catch (...) {
            if (installed) fs::rename(previous, dest);
            throw;
        }
    } catch (...) {
        removeFiles(staging);
        throw;
    }
    if (installed) removeFiles(previous);
}

int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR, int) {
    try {
        wchar_t base[MAX_PATH];
        if (FAILED(SHGetFolderPathW(nullptr, CSIDL_PROGRAM_FILES, nullptr, 0, base))) return 1;
        auto dest = fs::path(base) / L"Autodesk/ApplicationPlugins/ArxManager.bundle";
        TASKDIALOG_BUTTON buttons[] = {
            {101, tr(L"安装或更新", L"Install or update")},
            {102, tr(L"卸载 ArxManager", L"Uninstall ArxManager")}
        };
        TASKDIALOGCONFIG config{sizeof(config)};
        config.hInstance = GetModuleHandleW(nullptr);
        config.pszMainIcon = MAKEINTRESOURCEW(1);
        config.dwFlags = TDF_USE_COMMAND_LINKS | TDF_ALLOW_DIALOG_CANCELLATION | TDF_SIZE_TO_CONTENT;
        config.pszWindowTitle = title;
        config.pszMainInstruction = tr(L"ArxManager 插件管理器", L"ArxManager Setup");
        config.pszContent = dest.c_str();
        config.cButtons = fs::exists(dest) ? 2 : 1;
        config.pButtons = buttons;
        config.dwCommonButtons = TDCBF_CANCEL_BUTTON;
        int action = 0;
        if (FAILED(TaskDialogIndirect(&config, &action, nullptr, nullptr))) return 1;
        if (action != 101 && action != 102) return 0;
        if (running()) {
            MessageBoxW(nullptr, tr(L"请保存工作并退出 AutoCAD 后重试。", L"Save your work and close AutoCAD first."),
                        title, MB_ICONINFORMATION);
            return 1;
        }
        deploy(dest, action == 102);
        MessageBoxW(nullptr, action == 102 ?
            tr(L"已卸载 ArxManager。保留了用户的插件记录。", L"ArxManager was removed. Plugin history was kept.") :
            tr(L"安装完成。启动 AutoCAD 后打开 ArxManager 选项卡。", L"Open the ArxManager tab after starting AutoCAD."),
            title, MB_ICONINFORMATION);
        return 0;
    } catch (...) {
        MessageBoxW(nullptr, tr(L"操作失败，请检查安装目录、文件占用和写入权限。",
            L"Could not finish. Check the installation folder, file locks and permissions."), title, MB_ICONERROR);
        return 1;
    }
}
