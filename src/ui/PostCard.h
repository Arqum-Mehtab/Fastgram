#pragma once
#include "core/DynamicArray.h"
#include "ui/Page.h"
#include "ui/screens/ScreenManager.h"

struct PostPosition
{
    Id post=0;
    int index=0;
};

class PostCard
{
public:
    void draw(Page& page, ScreenManager& screens, const Post& post, bool detail=false);
    void tile(Page& page, ScreenManager& screens, Rectangle area, const Post& post);
private:
    void thumbnail(Page& page, Rectangle area, const Post& post, int selected);
    int& positionFor(Id post);
    DynamicArray<PostPosition> positions_;
    Id lastClick_=0;
    double clickTime_=0;
};
