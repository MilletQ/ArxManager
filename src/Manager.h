#pragma once

#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

namespace arxm {
namespace fs = std::filesystem;
using std::wstring;
inline bool chinese = false;
inline const wchar_t* tr(const wchar_t* zh, const wchar_t* en) { return chinese ? zh : en; }

bool appendTrustedFolder(wstring& paths, const fs::path& folder);

struct File {
    fs::path name;
    uintmax_t size;
    fs::file_time_type modified;
    bool operator==(const File& other) const {
        return name == other.name && size == other.size && modified == other.modified;
    }
};
using Snapshot = std::vector<File>;

enum class Action { None, Load, Unload, Reload, Again };

struct Plugin {
    fs::path source, active;
    Snapshot loaded, observed;
    uint64_t changedAt = 0;
    bool restore = false, replay = false;
    bool changed = false;
    Action pending = Action::None;
    wstring status = tr(L"未加载", L"Unloaded");
    wstring buildTime;
    std::vector<wstring> recent;
};

struct Host {
    virtual void prepareFolder(const fs::path& directory) = 0;
    virtual bool present(const fs::path& module) = 0;
    virtual wstring busyReason(const fs::path& module) = 0;
    virtual bool load(const fs::path& module) = 0;
    virtual bool unload(const fs::path& module) = 0;
    virtual bool run(const fs::path& module, const wstring& command) = 0;
    virtual void log(const wstring& message) = 0;
};

class Manager {
public:
    Manager(Host& host, fs::path directory);
    std::vector<Plugin> items;
    size_t selected = 0;
    Plugin* current();
    void add(const fs::path& path);
    void forget();
    void save();
    void poll(uint64_t now, bool idle);
    void request(Plugin& item, Action action, bool idle);
    void run(Plugin& item, const wstring& command);

private:
    Host& host;
    fs::path root;
    void update(Plugin& item, const wstring& status);
    void apply(Plugin& item, const Snapshot& files);
    void check(Plugin& item, uint64_t now, bool idle);
    void discard(const fs::path& module);
};
}
