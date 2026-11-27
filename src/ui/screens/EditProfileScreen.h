#pragma once
#include "ScrollScreen.h"
#include "ui/ImageEditor.h"
namespace ftg {
class EditProfileScreen final : public ScrollScreen {
public:
    explicit EditProfileScreen(UiContext& ui);
private:
    void render(Page& page, ScreenManager& screens) override;
    std::string display_, bio_, avatar_;
    bool private_;
    ImageEditor editor_;
};
}
