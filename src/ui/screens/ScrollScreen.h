#pragma once
#include "Screen.h"
#include "ui/Page.h"
namespace ftg {
    class ScrollScreen : public Screen {
    public:
        ScrollScreen(UiContext& context, std::string title);
        void draw(Rectangle content, ScreenManager& screens) ;
    protected:
        virtual void render(Page& page, ScreenManager& screens) = 0;
        UiContext& ui_;
        ScrollView scroll_{ {} };
    };
}
