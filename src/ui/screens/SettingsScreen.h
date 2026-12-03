#pragma once
#include "ScrollScreen.h"

class SettingsScreen final : public ScrollScreen
{
public:
    explicit SettingsScreen(UiContext& ui);
private:
    void render(Page& page, ScreenManager& screens) override;
};
