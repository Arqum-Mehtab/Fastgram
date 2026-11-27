#include "ScreenManager.h"
#include <stdexcept>
#include <utility>

namespace ftg {
void ScreenManager::setEntry(std::unique_ptr<Screen> entry) { entry_ = std::move(entry); }
void ScreenManager::setTab(Tab tab, std::unique_ptr<Screen> screen) {
    tabs_.at(static_cast<unsigned>(tab)) = std::move(screen);
}
void ScreenManager::setActive(bool active) { change_ = active ? Change::Activate : Change::Deactivate; }
void ScreenManager::select(Tab tab) { nextTab_ = tab; change_ = Change::Select; }
void ScreenManager::push(std::unique_ptr<Screen> screen) {
    if (!screen) throw std::invalid_argument("Cannot open an empty screen");
    nextDetail_ = std::move(screen);
    change_ = Change::Push;
}
void ScreenManager::back() { change_ = Change::Back; }
void ScreenManager::clear() { details_.clear(); nextDetail_.reset(); entry_.reset(); for (auto& tab : tabs_) tab.reset(); }

void ScreenManager::apply() {
    if (change_ != Change::None) ++revision_;
    switch (change_) {
    case Change::None: break;
    case Change::Push: details_.push_back(std::move(nextDetail_)); break;
    case Change::Back: if (hasDetail()) details_.pop_back(); break;
    case Change::Select: tab_ = nextTab_; details_.clear(); break;
    case Change::Activate: active_ = true; tab_ = Tab::Home; details_.clear(); break;
    case Change::Deactivate: active_ = false; details_.clear(); break;
    }
    nextDetail_.reset();
    change_ = Change::None;
}

Screen& ScreenManager::current() const {
    auto* screen = hasDetail() ? details_.back().get() :
        (active_ ? tabs_.at(static_cast<unsigned>(tab_)).get() : entry_.get());
    if (!screen) throw std::logic_error("The requested FASTagram screen was not registered");
    return *screen;
}
}
