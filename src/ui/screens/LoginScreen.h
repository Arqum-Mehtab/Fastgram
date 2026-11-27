#pragma once
#include "ScrollScreen.h"
namespace ftg {
class LoginScreen final : public ScrollScreen {
public:
    explicit LoginScreen(UiContext& ui, bool addAccount = false);
private:
    void render(Page& page, ScreenManager& screens) override;
    std::string username_, password_;
    bool addAccount_;
};
}
