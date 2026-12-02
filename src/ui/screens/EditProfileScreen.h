#pragma once
#include "ScrollScreen.h"
#include "ui/ImageEditor.h"

class EditProfileScreen final : public ScrollScreen
{
public:
    explicit EditProfileScreen(UiContext& ui);
private:
    void render(Page& page, ScreenManager& screens) override;
    static bool onPickAvatar(const std::string& file, void* context);
    std::string display_;
    std::string bio_;
    std::string avatar_;
    bool private_;
    ImageEditor editor_;
};
