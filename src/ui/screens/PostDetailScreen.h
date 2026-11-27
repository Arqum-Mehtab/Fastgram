#pragma once
#include "ScrollScreen.h"
#include "ui/PostCard.h"
#include <set>

namespace ftg {
class PostDetailScreen final : public ScrollScreen {
public:
    PostDetailScreen(UiContext& ui, Id post);
private:
    void render(Page& page, ScreenManager& screens) override;
    void thread(Page& page, ScreenManager& screens, Id parent, unsigned depth);
    Id post_, replyingTo_ = 0;
    PostCard card_;
    std::string comment_, caption_;
    std::set<Id> collapsed_;
    bool editing_ = false;
    float commentAt_ = 0;
};
}
