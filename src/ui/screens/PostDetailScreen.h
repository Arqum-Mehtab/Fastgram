#pragma once
#include "ScrollScreen.h"
#include "core/DynamicArray.h"
#include "ui/PostCard.h"

class PostDetailScreen final : public ScrollScreen
{
public:
    PostDetailScreen(UiContext& ui, Id post);
private:
    void render(Page& page, ScreenManager& screens) override;
    void thread(Page& page, ScreenManager& screens, Id parent, int depth);
    Id post_;
    Id replyingTo_=0;
    PostCard card_;
    std::string comment_;
    std::string caption_;
    DynamicArray<Id> collapsed_;
    bool editing_=false;
    float commentAt_=0;
};
