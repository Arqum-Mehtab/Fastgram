#pragma once
#include "ScrollScreen.h"
#include "ui/PostCard.h"
namespace ftg {
class TagScreen final : public ScrollScreen {
public:
    TagScreen(UiContext& ui, std::string tag);
private:
    void render(Page& page, ScreenManager& screens) override;
    std::string tag_;
    PostCard cards_;
};
}
