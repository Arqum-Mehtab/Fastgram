#pragma once
#include "ScrollScreen.h"

class ChatsScreen final : public ScrollScreen
{
public:
    explicit ChatsScreen(UiContext& ui);
private:
    void render(Page& page, ScreenManager& screens) override;
    std::string query_;
};
