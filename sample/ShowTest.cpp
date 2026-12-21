#include <windows.h>
#include <filesystem>
#include "rxregsvc.h"
#include "aced.h"
#include "acedads.h"
#include "acutads.h"
#include "PAL/api/AcLocale.h"

namespace {
std::filesystem::path menu;

void showTest() {
    const wchar_t* message = L"test1";
    acutPrintf(L"\nShowTest: %ls", message);
    MessageBoxW(adsw_acadMainWnd(), message, L"ShowTest", MB_OK | MB_ICONINFORMATION);
}
}

extern "C" __declspec(dllexport) AcRx::AppRetCode acrxEntryPoint(AcRx::AppMsgCode msg, void* app) {
    if (msg == AcRx::kInitAppMsg) {
        acrxDynamicLinker->registerAppMDIAware(app);
        acrxDynamicLinker->unlockApplication(app);
        if (acedRegCmds->addCommand(L"AMSHOWTEST", L"AMSHOWTEST", L"AMSHOWTEST",
                                   ACRX_CMD_MODAL, showTest) != Acad::eOk) return AcRx::kRetError;
        HMODULE self = nullptr;
        GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           reinterpret_cast<LPCWSTR>(&showTest), &self);
        wchar_t path[32768];
        GetModuleFileNameW(self, path, _countof(path));
        auto zh = _wcsicmp(acrxProductLocale().iso2LangName(), L"zh") == 0;
        auto file = std::filesystem::path(path).parent_path() / (zh ? "ShowTest.zh.cuix" : "ShowTest.en.cuix");
        if (!acedIsMenuGroupLoaded(L"AMSHOWTEST") && acedLoadPartialMenu(file.c_str())) menu = file;
    } else if (msg == AcRx::kUnloadAppMsg) {
        if (!menu.empty()) acedUnloadPartialMenu(menu.c_str());
        acedRegCmds->removeGroup(L"AMSHOWTEST");
    }
    return AcRx::kRetOK;
}
