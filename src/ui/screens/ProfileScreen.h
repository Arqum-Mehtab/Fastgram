#pragma once
#include "ScrollScreen.h"
#include "ui/PostCard.h"
#include <string>

class ProfileScreen : public ScrollScreen
{
public:
    explicit ProfileScreen(UiContext& ui, Id profile=0, const std::string& title="Profile");
protected:
    void render(Page& page, ScreenManager& screens) override;
    virtual void extras(Page&, ScreenManager&, Id) {}
    Id profile_;
private:
    bool showOptions_=false;
    bool photos_=false;
    PostCard cards_;
};
