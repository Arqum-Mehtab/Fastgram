#pragma once
#include "ui/Page.h"
#include "ui/screens/ScreenManager.h"

namespace ftg {
void openProfile(UiContext& ui, ScreenManager& screens, Id id);
void textLinks(Page& page, ScreenManager& screens, std::string_view text);
bool accountRow(Page& page, const Account& account, bool role = false);
}
