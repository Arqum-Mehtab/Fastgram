#pragma once
#include "ProfileScreen.h"

class SocietyScreen final : public ProfileScreen
{
public:
    SocietyScreen(UiContext& ui, Id society);
private:
    void extras(Page& page, ScreenManager& screens, Id society) override;
};
