#pragma once
#include "ui/Page.h"
#include "ui/screens/ScreenManager.h"
#include <string>

void openProfile(UiContext& ui, ScreenManager& screens, Id id);
void textLinks(Page& page, ScreenManager& screens, const std::string& text);
bool accountRow(Page& page, const Account& account, bool role=false);
