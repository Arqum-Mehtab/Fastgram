#pragma once
#include "Screen.h"
#include "ui/Page.h"
#include <string>

class ScrollScreen : public Screen
{
public:
    ScrollScreen(UiContext& context, const std::string& title);
    void draw(Rectangle content, ScreenManager& screens) final;
protected:
    virtual void render(Page& page, ScreenManager& screens)=0;
    UiContext& ui_;
    ScrollView scroll_{{}};
};
