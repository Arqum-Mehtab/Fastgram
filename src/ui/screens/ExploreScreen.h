#pragma once
#include "ScrollScreen.h"
#include "ui/PostCard.h"
namespace ftg {
class ExploreScreen final : public ScrollScreen {
public:
    explicit ExploreScreen(UiContext& ui);
private:
    void render(Page& page, ScreenManager& screens) override;
    std::string query_;
    int mode_ = 0;
    PostCard grid_;
};
}
