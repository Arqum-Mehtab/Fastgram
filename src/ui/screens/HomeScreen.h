#pragma once
#include "ScrollScreen.h"
#include "ui/PostCard.h"
namespace ftg {
class HomeScreen final : public ScrollScreen {
public:
    explicit HomeScreen(UiContext& ui);
private:
    void render(Page& page, ScreenManager& screens) override;
    FeedSort sort_ = FeedSort::Newest;
    PostCard cards_;
};
}
