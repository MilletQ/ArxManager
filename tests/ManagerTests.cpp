#include "../src/Manager.h"
#include "../setup/Setup.cpp"
#include <cassert>
#include <iostream>

using namespace arxm;

struct TestHost : Host {
    HMODULE handle = nullptr;
    bool blocked = false;
    int loads = 0, runs = 0;
    bool present(const fs::path& p) override { return GetModuleHandleW(p.c_str()) != nullptr; }
    wstring busyReason(const fs::path&) override { return blocked ? L"busy" : L""; }
    bool load(const fs::path& path) override {
        assert(!handle);
        ++loads;
        handle = LoadLibraryW(path.c_str());
        return handle != nullptr;
    }
    bool unload(const fs::path&) override {
        assert(handle && !blocked);
        auto ok = FreeLibrary(handle);
        handle = nullptr;
        return ok;
    }
    bool run(const fs::path&, const wstring& command) override {
        ++runs;
        return command == L"SHOWTEST";
    }
    void log(const wstring&) override {}
    std::string show() {
        auto fn = reinterpret_cast<const char*(*)()>(GetProcAddress(handle, "ShowTest"));
        assert(fn);
        return fn();
    }
};

int main() {
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOOPENFILEERRORBOX);
    auto dir = fs::current_path() / std::to_wstring(GetCurrentProcessId());
    assert(fs::create_directory(dir));
    auto dest = dir / "ArxManager.bundle";
    deploy(dest, false);
    for (auto file : files) assert(fs::file_size(dest / file) > 0);
    // 模拟从只含 2020–2024 的旧版升级。
    for (int year = 2025; year <= 2027; ++year) {
        auto folder = dest / "Contents" / std::to_wstring(year);
        assert(fs::remove(folder / "ArxManager.arx"));
        assert(fs::remove(folder));
    }
    deploy(dest, false);
    for (int year = 2020; year <= 2027; ++year) {
        std::ifstream arx(dest / "Contents" / std::to_wstring(year) / "ArxManager.arx", std::ios::binary);
        assert(arx.get() == 'M' && arx.get() == 'Z');
    }
    deploy(dest, true);
    assert(!fs::exists(dest));

    auto src = dir / L"插件 目录" / L"Sample.arx";
    auto resource = src.parent_path() / L"图标" / L"test.txt";
    fs::create_directories(resource.parent_path());
    std::ofstream(resource) << "test";
    fs::copy_file("v1.dll", src);
    fs::copy_file("v1.dll", src.parent_path() / "Other.arx");
    auto profile = dir / "profile";
    TestHost host;
    Manager m(host, profile);
    m.add(src);
    m.add(src);
    assert(m.items.size() == 1);
    auto& p = *m.current();
    m.request(p, Action::Load, true);
    assert(p.restore && host.show() == "test1" && p.active != src);
    auto old = p.active;
    assert(fs::exists(old.parent_path() / L"图标" / L"test.txt"));
    assert(!fs::exists(old.parent_path() / L"Other.arx"));
    assert(Manager(host, profile).current()->pending == Action::Load);

    fs::remove(src);
    m.poll(500, true);
    assert(host.show() == "test1");
    fs::copy_file("v2.dll", src);
    fs::last_write_time(src, fs::last_write_time(old) + std::chrono::seconds(2));
    m.poll(1000, true);
    m.poll(1250, true);
    assert(host.show() == "test1");
    m.poll(1500, false);
    assert(host.show() == "test1");
    auto writer = CreateFileW(src.c_str(), GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE,
                              nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    assert(writer != INVALID_HANDLE_VALUE);
    m.poll(1600, true);
    assert(host.show() == "test1");
    CloseHandle(writer);
    host.blocked = true;
    m.poll(1750, true);
    assert(host.show() == "test1");
    host.blocked = false;
    p.recent.push_back(L"SHOWTEST");
    p.replay = true;
    m.poll(2000, true);
    assert(host.show() == "test2" && host.runs == 1);
    assert(!fs::exists(old.parent_path()));

    auto good = p.active;
    std::ofstream(src, std::ios::binary) << "invalid";
    m.poll(3000, true);
    m.poll(3500, true);
    assert(host.show() == "test2" && p.active == good && host.runs == 1);
    int loads = host.loads;
    m.poll(4000, true);
    assert(host.loads == loads);

    fs::copy_file("v2.dll", src, fs::copy_options::overwrite_existing);
    host.unload(p.active);
    Manager restarted(host, profile);
    restarted.poll(5000, true);
    restarted.poll(5500, true);
    assert(host.show() == "test2");
    restarted.request(*restarted.current(), Action::Unload, true);
    assert(!host.handle && !restarted.current()->restore);
    Manager stopped(host, profile);
    stopped.poll(6000, true);
    stopped.poll(6500, true);
    assert(!host.handle && stopped.current()->pending == Action::None);
    stopped.forget();
    assert(Manager(host, profile).items.empty());
    chinese = true;
    assert(Plugin{}.status == L"未加载");
    fs::remove_all(dir);
    std::wcout << L"PASS: install/update/uninstall, shadow copy, test1 -> test2, busy, rollback, restart, unload, i18n\n";
}
