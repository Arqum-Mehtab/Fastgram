#pragma once
#include "DataDirectoryLock.h"
#include "ui/screens/ScreenManager.h"
#include "ui/UiContext.h"
#include <string>

class Application
{
public:
    Application(const std::string& data, const std::string& resources, bool demo);
    int run(bool smokeTest, bool demoView, bool capture);
private:
    void registerTabs();
    void seedImages();
    void frame();
    DataDirectoryLock lock_;
    Workspace data_;
    UiContext ui_;
    ScreenManager screens_;
    unsigned int revision_=0;
    Id previousAccount_=0;
    std::string lastTooltip_;
    double hoverAt_=0;
};
