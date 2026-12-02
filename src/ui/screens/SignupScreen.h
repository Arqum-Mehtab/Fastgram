#pragma once
#include "ScrollScreen.h"

class SignupScreen final : public ScrollScreen
{
public:
    explicit SignupScreen(UiContext& ui);
private:
    void render(Page& page, ScreenManager& screens) override;
    std::string username_;
    std::string display_;
    std::string password_;
    std::string roll_;
};
