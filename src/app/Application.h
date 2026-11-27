#pragma once
#include "DataDirectoryLock.h"
#include "ui/screens/ScreenManager.h"
#include "ui/UiContext.h"

namespace ftg {
class Application {
public:
    Application(std::filesystem::path data, std::filesystem::path resources, bool demo);
    int run(bool smokeTest, bool demoView, bool capture);
private:
    void registerTabs();
    void seedImages();
    void frame();
    DataDirectoryLock lock_;
    Workspace data_;
    UiContext ui_;
    ScreenManager screens_;
    unsigned revision_ = 0;
    Id previousAccount_ = 0;
    std::string lastTooltip_;
    double hoverAt_ = 0;
};
}
