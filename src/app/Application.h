#pragma once
#include "ui/screens/ScreenManager.h"

namespace ftg {
class Application {
public:
    Application();
    int run(bool smokeTest);
private:
    void frame();
    ScreenManager screens_;
};
}
