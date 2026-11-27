#pragma once
#include "ScrollScreen.h"

namespace ftg {
class NotificationsScreen final : public ScrollScreen {
public:
    explicit NotificationsScreen(UiContext& ui);
private:
    void render(Page& page, ScreenManager& screens) override;
};
}
