#pragma once
#include "Screen.h"

namespace ftg {
class StartupScreen : public Screen {
public:
    StartupScreen();
    void draw(Rectangle content, ScreenManager& screens) override;
};
}
