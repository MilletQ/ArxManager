#include <afxwin.h>
#include <afxext.h>
#include <afxcmn.h>
#include <afxdllx.h>
#include "AcExtensionModule.h"
#include "adui.h"
#include "acedads.h"
#include "Panel.h"
#include <algorithm>
#include <deque>
#include <memory>

AC_IMPLEMENT_EXTENSION_MODULE(extension)

extern "C" BOOL WINAPI DllMain(HINSTANCE instance, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) return extension.AttachInstance(instance);
    if (reason == DLL_PROCESS_DETACH) extension.DetachInstance();
    return TRUE;
}

namespace arxm {
namespace {
enum Id {
    Add = 201, LoadButton, Reload, Unload, Folder, Remove, Plugins, Path, Info,
    Replay, Recent, Execute, Log, Cancel
};

std::deque<wstring> messages;

class Panel : public CAdUiDockControlBar {
    CListCtrl list;
    CComboBox recent;
    CListBox log;
    CFont font;
    bool syncing = false;
    std::vector<wstring> previous;
    int dpi = 96;

    int px(int value) const { return MulDiv(value, dpi, 96); }

    void layout() {
        if (!log.GetSafeHwnd()) return;
        CRect rc;
        GetClientRect(rc);
        int gap = px(6), width = std::max(px(230), rc.Width() - gap * 2);
        int y = (IsFloating() ? 0 : GetTitleBarSize()) + gap;
        int row = px(26), col = (width + gap) / 3;
        auto place = [&](int id, int x, int w, int h) {
            GetDlgItem(id)->MoveWindow(gap + x, y, w, h);
        };
        for (int id = Add; id <= Remove; ++id) {
            int index = (id - Add) % 3;
            place(id, index * col, index == 2 ? width - col * 2 : col - gap, row);
            if (index == 2) y += row + gap;
        }
        int height = std::max(px(82), (rc.Height() - y - 6 * (row + gap)) * 3 / 5);
        place(Plugins, 0, width, height);
        list.SetColumnWidth(0, std::max(px(100), width - px(228)));
        y += height + gap;
        place(Path, 0, width, row);
        y += row + gap;
        place(Info, 0, width, row);
        y += row;
        place(Replay, 0, width - px(80), row);
        place(Cancel, width - px(80), px(80), row);
        y += row + gap;
        place(Recent, 0, width - px(86), px(220));
        place(Execute, width - px(80), px(80), row);
        y += row + gap;
        place(Log, 0, width, std::max(px(40), rc.Height() - y - gap));
    }

    BOOL OnCommand(WPARAM wp, LPARAM lp) override {
        int id = LOWORD(wp);
        if (id < Add || id > Cancel || HIWORD(wp) != BN_CLICKED)
            return CAdUiDockControlBar::OnCommand(wp, lp);
        invoke([&](Manager& m) {
            if (id == Add) return addFromDialog(m);
            auto p = m.current();
            if (!p) return;
            switch (id) {
            case LoadButton: m.request(*p, Action::Load, false); break;
            case Unload: m.request(*p, Action::Unload, false); break;
            case Reload: m.request(*p, Action::Reload, false); break;
            case Cancel: m.request(*p, Action::None, false); break;
            case Remove: m.forget(); break;
            case Folder:
                ::ShellExecuteW(m_hWnd, L"open", p->source.parent_path().c_str(), nullptr, nullptr, SW_SHOW);
                break;
            case Replay:
                p->replay = IsDlgButtonChecked(Replay) == BST_CHECKED;
                break;
            case Execute: {
                auto index = recent.GetCurSel();
                if (index < 0 || static_cast<size_t>(index) >= p->recent.size()) return;
                std::rotate(p->recent.begin(), p->recent.begin() + index, p->recent.begin() + index + 1);
                m.request(*p, Action::Again, false);
                break;
            }
            }
        });
        return TRUE;
    }

    BOOL OnNotify(WPARAM wp, LPARAM lp, LRESULT* result) override {
        auto header = reinterpret_cast<NMHDR*>(lp);
        if (!syncing && wp == Plugins && header->code == LVN_ITEMCHANGED) {
            auto change = reinterpret_cast<NMLISTVIEW*>(lp);
            if ((change->uNewState & LVIS_SELECTED) && !(change->uOldState & LVIS_SELECTED)) {
                invoke([&](Manager& m) { m.selected = change->iItem; });
            }
        }
        return CAdUiDockControlBar::OnNotify(wp, lp, result);
    }

    DECLARE_MESSAGE_MAP()
    afx_msg void OnSize(UINT type, int cx, int cy) {
        CAdUiDockControlBar::OnSize(type, cx, cy);
        layout();
    }

public:
    bool init(CFrameWnd* frame) {
        CLSID tool = {0x70c17d3b, 0x3625, 0x49de, {0xb3,0x89,0x25,0xb6,0xf3,0x85,0x24,0x31}};
        SetToolID(&tool);
        dpi = GetDpiForWindow(frame->GetSafeHwnd());
        CRect rect(px(120), px(120), px(540), px(710));
        if (!Create(frame, L"ArxManager", 0x5a38, WS_CHILD | WS_CLIPCHILDREN | CBRS_LEFT, rect)) return false;
        EnableDocking(CBRS_ALIGN_LEFT | CBRS_ALIGN_RIGHT);
        InitFloatingPosition(&rect);
        RestoreControlBar(AFX_IDW_DOCKBAR_RIGHT, &rect);

        font.CreatePointFont(90, L"Microsoft YaHei UI");
        constexpr DWORD style = WS_CHILD | WS_VISIBLE | WS_TABSTOP;
        auto control = [&](int id, const wchar_t* type, const wchar_t* text, DWORD extra) {
            ::CreateWindowW(type, text, style | extra, 0, 0, 0, 0, m_hWnd,
                reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), AfxGetInstanceHandle(), nullptr);
        };
        const wchar_t* labels[] = {tr(L"添加并加载", L"Load ARX…"), tr(L"加载", L"Load"), tr(L"重载", L"Reload"), tr(L"卸载", L"Unload"), tr(L"打开目录", L"Open folder"), tr(L"移除", L"Forget")};
        for (int id = Add; id <= Remove; ++id) control(id, L"BUTTON", labels[id - Add], BS_PUSHBUTTON);
        list.Create(style | WS_BORDER | LVS_REPORT | LVS_SINGLESEL | LVS_SHOWSELALWAYS | LVS_NOSORTHEADER,
                    CRect(), this, Plugins);
        list.SetExtendedStyle(LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER | LVS_EX_LABELTIP);
        list.InsertColumn(0, tr(L"插件", L"Plugin"), LVCFMT_LEFT, px(160));
        list.InsertColumn(1, tr(L"状态", L"Status"), LVCFMT_LEFT, px(98));
        list.InsertColumn(2, tr(L"构建文件时间", L"Build file time"), LVCFMT_LEFT, px(112));
        control(Path, L"EDIT", L"", ES_READONLY | ES_AUTOHSCROLL | WS_BORDER);
        control(Info, L"STATIC", L"", SS_LEFT | SS_CENTERIMAGE);
        control(Replay, L"BUTTON", tr(L"重载后执行上次命令", L"Run last command after reload"), BS_AUTOCHECKBOX);
        control(Cancel, L"BUTTON", tr(L"取消等待", L"Cancel"), BS_PUSHBUTTON);
        recent.Create(style | CBS_DROPDOWNLIST | WS_VSCROLL, CRect(), this, Recent);
        control(Execute, L"BUTTON", tr(L"执行", L"Run"), BS_PUSHBUTTON);
        log.Create(style | WS_BORDER | WS_VSCROLL | WS_HSCROLL | LBS_NOINTEGRALHEIGHT, CRect(), this, Log);
        log.SetHorizontalExtent(px(1000));
        for (int id = Add; id <= Cancel; ++id) {
            auto child = GetDlgItem(id);
            if (!child) return false;
            child->SetFont(&font);
        }
        for (const auto& line : messages) append(line);
        layout();
        return true;
    }

    void append(const wstring& text) {
        if (!log.GetSafeHwnd()) return;
        if (log.GetCount() >= 100) log.DeleteString(0);
        log.SetTopIndex(log.AddString(text.c_str()));
    }

    void sync(Manager& m) {
        if (!list.GetSafeHwnd()) return;
        syncing = true;
        int count = static_cast<int>(m.items.size());
        while (list.GetItemCount() > count) list.DeleteItem(count);
        for (int i = 0; i < count; ++i) {
            auto& item = m.items[i];
            if (i == list.GetItemCount()) list.InsertItem(i, L"");
            wstring fields[] = {item.source.stem().wstring(), item.status, item.buildTime};
            for (int j = 0; j < 3; ++j)
                if (list.GetItemText(i, j) != fields[j].c_str()) list.SetItemText(i, j, fields[j].c_str());
        }
        auto p = m.current();
        if (p && list.GetNextItem(-1, LVNI_SELECTED) != static_cast<int>(m.selected)) {
            list.SetItemState(static_cast<int>(m.selected), LVIS_SELECTED, LVIS_SELECTED);
            list.EnsureVisible(static_cast<int>(m.selected), FALSE);
        }
        CString current;
        GetDlgItemText(Path, current);
        auto path = p ? p->source.c_str() : L"";
        if (current != path) SetDlgItemText(Path, path);
        GetDlgItemText(Info, current);
        auto info = p && p->restore ? tr(L"自动重载 · 启动时恢复", L"Auto-reload · Restore at startup") : tr(L"载入后自动重载并在启动时恢复", L"Load to enable auto-reload and startup restore");
        if (current != info) SetDlgItemText(Info, info);
        CheckDlgButton(Replay, p && p->replay);
        bool active = p && !p->active.empty();
        GetDlgItem(LoadButton)->EnableWindow(p && !active);
        GetDlgItem(Unload)->EnableWindow(p && (active || p->restore || p->pending != Action::None));
        GetDlgItem(Reload)->EnableWindow(active);
        GetDlgItem(Remove)->EnableWindow(p && !active);
        GetDlgItem(Cancel)->EnableWindow(p && (p->changed || p->pending != Action::None));
        for (int id : {Folder, Replay}) GetDlgItem(id)->EnableWindow(p != nullptr);
        if (!p || previous != p->recent) {
            recent.ResetContent();
            previous = p ? p->recent : std::vector<wstring>{};
            for (const auto& name : previous) recent.AddString(name.c_str());
            recent.SetCurSel(0);
        }
        GetDlgItem(Execute)->EnableWindow(active && !previous.empty());
        syncing = false;
    }
};

BEGIN_MESSAGE_MAP(Panel, CAdUiDockControlBar)
    ON_WM_SIZE()
END_MESSAGE_MAP()

std::unique_ptr<Panel> panel;
}

void addFromDialog(Manager& manager) {
    wchar_t path[32768]{};
    OPENFILENAMEW dialog{sizeof(dialog)};
    dialog.hwndOwner = adsw_acadMainWnd();
    dialog.lpstrTitle = tr(L"选择独立编译目录中的 ARX（同时复制同目录资源）", L"Select an ARX in a dedicated build folder (resources will be copied)");
    dialog.lpstrFilter = tr(L"ObjectARX 插件 (*.arx)\0*.arx\0", L"ObjectARX plugins (*.arx)\0*.arx\0");
    dialog.lpstrFile = path;
    dialog.nMaxFile = _countof(path);
    dialog.Flags = OFN_FILEMUSTEXIST | OFN_NOCHANGEDIR | OFN_EXPLORER;
    if (!GetOpenFileNameW(&dialog)) return;
    manager.add(path);
    manager.save();
    manager.request(*manager.current(), Action::Load, false);
}

void showPanel(Manager& manager) {
    auto frame = DYNAMIC_DOWNCAST(CFrameWnd, AfxGetMainWnd());
    if (!frame) return;
    if (!panel || !panel->GetSafeHwnd()) {
        InitAdUiDLL();
        panel = std::make_unique<Panel>();
        if (!panel->init(frame)) {
            closePanel();
            throw std::runtime_error("panel");
        }
    }
    frame->ShowControlBar(panel.get(), TRUE, FALSE);
    panel->sync(manager);
}

void refreshPanel(Manager& manager) {
    if (panel && panel->GetSafeHwnd() && panel->IsWindowVisible()) panel->sync(manager);
}

void closePanel() {
    if (panel && panel->GetSafeHwnd()) panel->DestroyWindow();
    panel.reset();
}

void logLine(const wstring& message) {
    SYSTEMTIME t;
    GetLocalTime(&t);
    wchar_t time[16];
    swprintf_s(time, L"%02d:%02d:%02d  ", t.wHour, t.wMinute, t.wSecond);
    if (messages.size() >= 100) messages.pop_front();
    messages.push_back(time + message);
    if (panel) panel->append(messages.back());
}
}
