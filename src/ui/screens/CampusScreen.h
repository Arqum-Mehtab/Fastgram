#pragma once
#include "ScrollScreen.h"
#include "ui/PostCard.h"
namespace ftg {
class CampusScreen final : public ScrollScreen {
public:
    explicit CampusScreen(UiContext& ui);
private:
    void render(Page& page, ScreenManager& screens) override;
    int column_ = 0;
    PostCard cards_;
    std::string groupName_;
};
}
