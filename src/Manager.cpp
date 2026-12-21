#include "Manager.h"
#include <windows.h>
#include <algorithm>
#include <fstream>
#include <stdexcept>

namespace arxm {
namespace {
constexpr auto cacheName = L".ArxManager";

bool same(const fs::path& a, const fs::path& b) {
    return _wcsicmp(a.c_str(), b.c_str()) == 0;
}

bool isPlugin(const fs::path& path) {
    return path.is_absolute() && same(path.extension(), L".arx") &&
           !same(path.filename(), L"ArxManager.arx");
}

bool contains(const fs::path& parent, fs::path child) {
    while (!same(parent, child)) {
        if (child == child.root_path()) return false;
        child = child.parent_path();
    }
    return true;
}

Snapshot inspect(const fs::path& source) {
    Snapshot result;
    const auto dir = source.parent_path();
    bool found = false;
    uintmax_t total = 0;
    for (fs::recursive_directory_iterator it(dir), end; it != end; ++it) {
        const auto& path = it->path();
        auto attrs = GetFileAttributesW(path.c_str());
        if (attrs == INVALID_FILE_ATTRIBUTES) throw std::runtime_error("stat");
        if ((attrs & FILE_ATTRIBUTE_REPARSE_POINT) || path.filename().native().front() == L'.') {
            it.disable_recursion_pending();
            continue;
        }
        if (it->is_directory()) continue;
        if (!it->is_regular_file()) continue;
        auto ext = path.extension();
        if (same(path, source)) found = true;
        else if (same(ext, L".arx") || same(ext, L".obj") || same(ext, L".lib") ||
                 same(ext, L".exp") || same(ext, L".ilk") || same(ext, L".tmp")) continue;
        const auto size = it->file_size();
        total += size;
        if (result.size() >= 4096 || total > 512ull * 1024 * 1024)
            throw std::length_error("too large");
        result.push_back({path.lexically_relative(dir), size, it->last_write_time()});
    }
    if (!found) throw std::runtime_error("missing arx");
    std::sort(result.begin(), result.end(), [](const File& a, const File& b) { return a.name < b.name; });
    return result;
}

wstring timestamp(const fs::path& path) {
    WIN32_FILE_ATTRIBUTE_DATA data{};
    FILETIME local{};
    SYSTEMTIME t{};
    if (!GetFileAttributesExW(path.c_str(), GetFileExInfoStandard, &data) ||
        !FileTimeToLocalFileTime(&data.ftLastWriteTime, &local) || !FileTimeToSystemTime(&local, &t)) return {};
    wchar_t buf[32];
    swprintf_s(buf, L"%02d-%02d %02d:%02d:%02d", t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond);
    return buf;
}

void cleanPreviousSessions(const fs::path& cache) {
    if (GetFileAttributesW(cache.c_str()) & FILE_ATTRIBUTE_REPARSE_POINT) return;
    std::error_code ec;
    for (fs::directory_iterator it(cache, ec), end; !ec && it != end; it.increment(ec)) {
        const auto& dir = it->path();
        GUID id{};
        if (dir.filename().native().size() != 38 || FAILED(IIDFromString(dir.filename().c_str(), &id)) ||
            (GetFileAttributesW(dir.c_str()) & FILE_ATTRIBUTE_REPARSE_POINT)) continue;
        DWORD pid = 0;
        std::ifstream(dir / ".arxmanager") >> pid;
        if (!pid || pid == GetCurrentProcessId()) continue;
        HANDLE process = OpenProcess(SYNCHRONIZE, FALSE, pid);
        if (process) CloseHandle(process);
        else if (GetLastError() == ERROR_INVALID_PARAMETER) fs::remove_all(dir, ec);
    }
}

fs::path newDirectory(const fs::path& source) {
    // inspect 跳过点号开头的目录，避免将旧副本再复制进新副本。
    auto cache = source.parent_path() / cacheName;
    fs::create_directory(cache);
    if (GetFileAttributesW(cache.c_str()) & FILE_ATTRIBUTE_REPARSE_POINT)
        throw std::runtime_error("invalid cache");
    cleanPreviousSessions(cache);
    GUID id{};
    wchar_t name[40];
    if (FAILED(CoCreateGuid(&id)) || !StringFromGUID2(id, name, 40))
        throw std::runtime_error("guid");
    auto dir = cache / name;
    if (!fs::create_directory(dir)) throw std::runtime_error("directory");
    std::ofstream marker(dir / ".arxmanager");
    if (!(marker << GetCurrentProcessId() << std::flush)) {
        marker.close();
        fs::remove(dir / ".arxmanager");
        fs::remove(dir);
        throw std::runtime_error("cache owner");
    }
    return dir;
}
}

bool appendTrustedFolder(wstring& paths, const fs::path& directory) {
    const auto folder = directory.has_filename() ? directory : directory.parent_path();
    if (!folder.is_absolute() || folder == folder.root_path() ||
        folder.native().find_first_of(L";\"*?\r\n") != wstring::npos) return false;
    for (size_t start = 0; start < paths.size();) {
        const auto end = paths.find(L';', start);
        auto value = paths.substr(start, end - start);
        if (value.size() >= 2 && value.front() == L'"' && value.back() == L'"')
            value = value.substr(1, value.size() - 2);
        fs::path entry(value);
        if (entry.is_absolute()) {
            if (!entry.has_filename()) entry = entry.parent_path();
            if (entry.filename() == L"..." && contains(entry.parent_path(), folder))
                return false;
        }
        if (end == wstring::npos) break;
        start = end + 1;
    }
    if (!paths.empty() && paths.back() != L';') paths += L';';
    paths += (folder / L"...").native();
    return true;
}

Manager::Manager(Host& host, fs::path directory) : host(host), root(std::move(directory)) {
    fs::create_directories(root);
    root = fs::canonical(root);
    cleanPreviousSessions(root / L"Shadow");
    std::ifstream input(root / "plugins.txt", std::ios::binary);
    std::string line;
    while (std::getline(input, line)) {
        if (line.size() < 3 || line[1] != '\t') continue;
        try {
            auto path = fs::u8path(line.substr(2));
            if (!isPlugin(path)) continue;
            auto count = items.size();
            add(path);
            if (items.size() == count) continue;
            auto& p = items.back();
            p.restore = line[0] == '1';
            if (p.restore) {
                p.pending = Action::Load;
                p.status = tr(L"等待恢复", L"Restoring");
            }
        } catch (const std::exception&) {
            host.log(tr(L"忽略不可用的历史路径", L"Skipped invalid history entry"));
        }
    }
    selected = 0;
}

Plugin* Manager::current() {
    return selected < items.size() ? &items[selected] : nullptr;
}

void Manager::add(const fs::path& path) {
    if (!isPlugin(path)) throw std::invalid_argument("arx");
    auto source = fs::weakly_canonical(path);
    if (!isPlugin(source) || contains(root, source) || contains(source.parent_path(), root) ||
        source.parent_path() == source.root_path() ||
        std::any_of(source.begin(), source.end(), [](const auto& part) { return same(part, cacheName); }))
        throw std::invalid_argument("overlapping paths");
    for (size_t i = 0; i < items.size(); ++i) {
        if (same(items[i].source, source)) {
            selected = i;
            return;
        }
    }
    selected = items.size();
    items.push_back(Plugin{source});
}

void Manager::forget() {
    auto p = current();
    if (!p) return;
    if (!p->active.empty()) {
        host.log(tr(L"请先卸载再移除", L"Unload the plugin before removing it"));
        return;
    }
    items.erase(items.begin() + selected);
    if (selected && selected == items.size()) --selected;
    save();
}

void Manager::save() {
    auto temp = root / (std::to_wstring(GetCurrentProcessId()) + L".tmp");
    std::ofstream out(temp, std::ios::binary | std::ios::trunc);
    for (auto& item : items)
        out << item.restore << '\t' << item.source.u8string() << '\n';
    out.close();
    if (!out || !MoveFileExW(temp.c_str(), (root / "plugins.txt").c_str(), MOVEFILE_REPLACE_EXISTING))
        host.log(tr(L"无法保存插件历史", L"Could not save plugin history"));
}

void Manager::update(Plugin& p, const wstring& status) {
    if (p.status == status) return;
    p.status = status;
    host.log(p.source.filename().wstring() + L"  " + status);
}

void Manager::discard(const fs::path& module) {
    if (module.empty() || host.present(module)) return;
    const auto dir = module.parent_path();
    GUID id{};
    DWORD pid = 0;
    if (dir.parent_path().filename() != cacheName || FAILED(IIDFromString(dir.filename().c_str(), &id)) ||
        (GetFileAttributesW(dir.parent_path().c_str()) & FILE_ATTRIBUTE_REPARSE_POINT) ||
        (GetFileAttributesW(dir.c_str()) & FILE_ATTRIBUTE_REPARSE_POINT)) return;
    std::ifstream(dir / ".arxmanager") >> pid;
    if (pid != GetCurrentProcessId()) return;
    std::error_code ec;
    fs::remove_all(dir, ec);
    if (ec) host.log(tr(L"副本暂未清理 ", L"Could not delete shadow copy: ") + dir.wstring());
}

void Manager::run(Plugin& p, const wstring& command) {
    if (p.active.empty() || command.empty() || !host.run(p.active, command))
        host.log(tr(L"没有可执行的本插件命令", L"No matching command in this plugin"));
}

void Manager::apply(Plugin& p, const Snapshot& files) {
    const auto action = p.pending;
    const auto old = p.active;
    if (!old.empty()) {
        auto reason = host.busyReason(old);
        if (!reason.empty()) {
            update(p, tr(L"等待 · ", L"Waiting · ") + reason);
            return;
        }
    }
    if (action == Action::Load || action == Action::Reload) {
        HANDLE source = CreateFileW(p.source.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr,
                                    OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (source == INVALID_HANDLE_VALUE) {
            update(p, tr(L"等待源文件", L"Waiting for files"));
            return;
        }
        CloseHandle(source);
    }
    p.pending = Action::None;
    if (action == Action::Unload) {
        if (!old.empty() && (!host.unload(old) || host.present(old))) {
            update(p, tr(L"卸载未完成", L"Unload failed"));
            return;
        }
        p.active.clear();
        p.restore = false;
        save();
        p.buildTime.clear();
        p.loaded.clear();
        discard(old);
        update(p, tr(L"未加载", L"Unloaded"));
        return;
    }
    if (old.empty() && host.present(p.source.filename())) {
        update(p, tr(L"同名模块已加载", L"Module name in use"));
        return;
    }

    // 先复制并复查整组文件，编译中途失败时保留原模块。
    fs::path next;
    try {
        next = newDirectory(p.source) / p.source.filename();
        for (const auto& f : files) {
            auto target = next.parent_path() / f.name;
            fs::create_directories(target.parent_path());
            fs::copy_file(p.source.parent_path() / f.name, target);
        }
        if (inspect(p.source) != files) {
            discard(next);
            p.pending = action;
            p.observed.clear();
            update(p, tr(L"等待编译完成", L"Building…"));
            return;
        }
        if (old.empty()) host.prepareFolder(p.source.parent_path());
    } catch (const std::exception&) {
        discard(next);
        update(p, tr(L"复制失败，请检查占用和空间", L"Copy failed. Check file locks and disk space."));
        return;
    }

    if (!old.empty() && (!host.unload(old) || host.present(old))) {
        discard(next);
        update(p, tr(L"卸载未完成", L"Unload failed"));
        return;
    }
    p.active.clear();
    if (host.load(next) && host.present(next)) {
        p.active = next;
        p.loaded = files;
        p.buildTime = timestamp(next);
        discard(old);
        if (!p.restore) {
            p.restore = true;
            save();
        }
        update(p, tr(L"已加载", L"Loaded"));
        if (!old.empty() && p.replay && !p.recent.empty()) run(p, p.recent.front());
        return;
    }

    discard(next);
    if (!old.empty() && !host.present(p.source.filename()) && host.load(old) && host.present(old)) {
        p.active = old;
        update(p, tr(L"加载失败，已回退", L"Rolled back"));
    } else {
        p.loaded.clear();
        p.buildTime.clear();
        if (!old.empty()) host.log(tr(L"保留旧副本 ", L"Previous copy kept at ") + old.wstring());
        update(p, old.empty() ? tr(L"加载失败", L"Load failed") : tr(L"回退失败", L"Rollback failed"));
    }
}

void Manager::check(Plugin& p, uint64_t now, bool idle) {
    if (!p.active.empty() && !host.present(p.active)) {
        discard(p.active);
        p.active.clear();
        p.buildTime.clear();
        p.loaded.clear();
        p.pending = Action::None;
        p.changed = false;
        update(p, tr(L"已从外部卸载", L"Unloaded externally"));
    }
    if (p.pending == Action::Unload || p.pending == Action::Again) {
        if (!idle) {
            update(p, tr(L"等待空闲", L"Waiting for idle"));
        } else if (p.pending == Action::Again) {
            p.pending = Action::None;
            run(p, p.recent.empty() ? L"" : p.recent.front());
            update(p, p.active.empty() ? tr(L"未加载", L"Unloaded") : tr(L"已加载", L"Loaded"));
        } else {
            apply(p, {});
        }
        return;
    }
    if (p.pending == Action::None && p.active.empty()) return;

    Snapshot files;
    try {
        // 平时只查询 ARX 本身，检测到重新生成后再等待整组资源稳定。
        if (p.pending == Action::None && !p.changed) {
            auto source = std::find_if(p.observed.begin(), p.observed.end(),
                [&](const File& f) { return same(f.name, p.source.filename()); });
            if (source != p.observed.end() && source->modified == fs::last_write_time(p.source) &&
                source->size == fs::file_size(p.source)) return;
        }
        files = inspect(p.source);
    } catch (const std::length_error&) {
        p.pending = Action::None;
        update(p, tr(L"请使用独立的小型输出目录", L"Use a smaller build folder"));
        return;
    } catch (const std::exception&) {
        p.observed.clear();
        update(p, tr(L"等待源文件", L"Waiting for files"));
        return;
    }
    if (files != p.observed) {
        p.observed = files;
        p.changedAt = now;
        p.changed = files != p.loaded;
        if (!p.changed && p.pending == Action::None) update(p, tr(L"已加载", L"Loaded"));
    }
    if (p.pending == Action::None && !p.changed) return;
    if (now - p.changedAt < 400) {
        update(p, tr(L"等待编译完成", L"Building…"));
        return;
    }
    if (!idle) {
        update(p, tr(L"等待空闲", L"Waiting for idle"));
        return;
    }
    if (p.pending == Action::None) p.pending = Action::Reload;
    // 失败后等待下一次文件变化或人工重试，避免反复弹出加载警告。
    p.changed = false;
    apply(p, files);
}

void Manager::poll(uint64_t now, bool idle) {
    for (auto& p : items) check(p, now, idle);
}

void Manager::request(Plugin& p, Action action, bool idle) {
    if (action == Action::Load && !p.active.empty()) {
        host.log(tr(L"当前插件已加载，可使用重载", L"Already loaded. Use Reload."));
        return;
    }
    p.pending = action;
    p.changed = false;
    if (action == Action::None) {
        update(p, p.active.empty() ? tr(L"未加载", L"Unloaded") : tr(L"已加载", L"Loaded"));
    } else if (idle && (action == Action::Load || action == Action::Reload)) {
        try {
            p.observed = inspect(p.source);
        } catch (const std::exception&) {
            p.pending = Action::None;
            update(p, tr(L"请检查源文件和目录大小", L"Check the file and build folder size"));
            return;
        }
        apply(p, p.observed);
    } else {
        check(p, GetTickCount64(), idle);
    }
}
}
