#pragma once
#include "Screen.h"
#include <array>
#include <memory>
#include <vector>

namespace ftg {
enum class Tab { Home, Explore, Create, Notifications, Profile, Count };

class ScreenManager {
public:
    void setEntry(std::unique_ptr<Screen> entry);
    void setTab(Tab tab, std::unique_ptr<Screen> screen);
    void setActive(bool active);
    void select(Tab tab);
    void push(std::unique_ptr<Screen> screen);
    void back();
    void clear();
    void apply();
    Screen& current() const;
    bool active() const { return active_; }
    bool hasDetail() const { return !details_.empty(); }
    Tab tab() const { return tab_; }
private:
    // These containers exclusively own the entry, persistent tabs and stacked screens.
    std::unique_ptr<Screen> entry_;
    std::array<std::unique_ptr<Screen>, static_cast<unsigned>(Tab::Count)> tabs_;
    std::vector<std::unique_ptr<Screen>> details_;
    std::unique_ptr<Screen> nextDetail_;
    enum class Change { None, Push, Back, Select, Activate, Deactivate };
    Change change_ = Change::None;
    Tab tab_ = Tab::Home;
    Tab nextTab_ = Tab::Home;
    bool active_ = false;
public:
    bool hasTab(Tab tab) const { return tabs_.at(static_cast<unsigned>(tab)) != nullptr; }
    unsigned revision() const { return revision_; }
private:
    unsigned revision_ = 0;
};
}
