#pragma once
#include "ScrollScreen.h"
#include "ui/PostCard.h"
namespace ftg {
class GroupScreen final : public ScrollScreen {
public:
    GroupScreen(UiContext& ui, Id group);
private:
    void render(Page& page, ScreenManager& screens) override;
    void members(Page& page, ScreenManager& screens, const Group& value);
    Id group_;
    bool showMembers_ = false;
    std::string invite_;
    PostCard cards_;
};
}
