#pragma once
#include "ScrollScreen.h"
namespace ftg {
class SignupScreen final : public ScrollScreen {
public:
    explicit SignupScreen(UiContext& ui);
private:
    void render(Page& page, ScreenManager& screens) override;
    std::string username_, display_, password_, roll_;
};
}
