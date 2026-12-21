#pragma once

#include "Manager.h"
#include <functional>

namespace arxm {
void invoke(const std::function<void(Manager&)>& action);
void showPanel(Manager& manager);
void refreshPanel(Manager& manager);
void closePanel();
void addFromDialog(Manager& manager);
void logLine(const wstring& message);
}
