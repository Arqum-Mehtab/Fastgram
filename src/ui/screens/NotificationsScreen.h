#pragma once
#include "ScrollScreen.h"

class NotificationsScreen final : public ScrollScreen
{
public:
    explicit NotificationsScreen(UiContext& ui);
private:
    void render(Page& page, ScreenManager& screens) override;
};
