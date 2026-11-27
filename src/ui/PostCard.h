#pragma once
#include "ui/Page.h"
#include "ui/screens/ScreenManager.h"
#include <map>

namespace ftg {
class PostCard {
public:
    void draw(Page& page, ScreenManager& screens, const Post& post, bool detail = false);
    void tile(Page& page, ScreenManager& screens, Rectangle area, const Post& post);
private:
    void thumbnail(Page& page, Rectangle area, const Post& post, std::size_t selected);
    std::map<Id, std::size_t> positions_;
    Id lastClick_ = 0;
    double clickTime_ = 0;
};
}
