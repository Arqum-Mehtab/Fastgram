#pragma once
#include "Screen.h"
#include "core/DynamicArray.h"

enum class Tab
{
    Home,
    Explore,
    Create,
    Notifications,
    Profile,
    Count
};

class ScreenManager
{
public:
    ScreenManager();
    ~ScreenManager();
    ScreenManager(const ScreenManager&)=delete;
    ScreenManager& operator=(const ScreenManager&)=delete;
    void setEntry(Screen* entry);
    void setTab(Tab tab, Screen* screen);
    void setActive(bool active);
    void select(Tab tab);
    void push(Screen* screen);
    void back();
    void clear();
    void apply();
    Screen& current() const;
    bool active() const
    {
        return active_;
    }
    bool hasDetail() const
    {
        return !details_.empty();
    }
    Tab tab() const
    {
        return tab_;
    }
    bool hasTab(Tab tab) const
    {
        return tabs_[static_cast<int>(tab)]!=nullptr;
    }
    unsigned int revision() const
    {
        return revision_;
    }
private:
    void clearDetails();
    Screen* entry_=nullptr;
    Screen* tabs_[5];
    DynamicArray<Screen*> details_;
    Screen* nextDetail_=nullptr;
    enum class Change
    {
        None,
        Push,
        Back,
        Select,
        Activate,
        Deactivate
    };
    Change change_=Change::None;
    Tab tab_=Tab::Home;
    Tab nextTab_=Tab::Home;
    bool active_=false;
    unsigned int revision_=0;
};
