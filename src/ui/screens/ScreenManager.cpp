#include "ScreenManager.h"
#include "core/Error.h"

ScreenManager::ScreenManager()
{
    for(int i=0;i<5;i++)
    {
        tabs_[i]=nullptr;
    }
}

ScreenManager::~ScreenManager()
{
    clear();
}

void ScreenManager::clearDetails()
{
    for(int i=0;i<details_.size();i++)
    {
        delete details_[i];
    }
    details_.clear();
}

void ScreenManager::setEntry(Screen* entry)
{
    delete entry_;
    entry_=entry;
}

void ScreenManager::setTab(Tab tab, Screen* screen)
{
    int idx=static_cast<int>(tab);
    delete tabs_[idx];
    tabs_[idx]=screen;
}

void ScreenManager::setActive(bool active)
{
    change_=active ? Change::Activate : Change::Deactivate;
}

void ScreenManager::select(Tab tab)
{
    nextTab_=tab;
    change_=Change::Select;
}

void ScreenManager::push(Screen* screen)
{
    if(screen==nullptr)
    {
        throw AppError("Cannot open an empty screen");
    }
    delete nextDetail_;
    nextDetail_=screen;
    change_=Change::Push;
}

void ScreenManager::back()
{
    change_=Change::Back;
}

void ScreenManager::clear()
{
    clearDetails();
    delete nextDetail_;
    nextDetail_=nullptr;
    delete entry_;
    entry_=nullptr;
    for(int i=0;i<5;i++)
    {
        delete tabs_[i];
        tabs_[i]=nullptr;
    }
}

void ScreenManager::apply()
{
    if(change_!=Change::None)
    {
        revision_++;
    }
    switch(change_)
    {
    case Change::None:
        break;
    case Change::Push:
        if(nextDetail_!=nullptr)
        {
            details_.push_back(nextDetail_);
            nextDetail_=nullptr;
        }
        break;
    case Change::Back:
        if(hasDetail())
        {
            delete details_.back();
            details_.pop_back();
        }
        break;
    case Change::Select:
        tab_=nextTab_;
        clearDetails();
        break;
    case Change::Activate:
        active_=true;
        tab_=Tab::Home;
        clearDetails();
        break;
    case Change::Deactivate:
        active_=false;
        clearDetails();
        break;
    }
    delete nextDetail_;
    nextDetail_=nullptr;
    change_=Change::None;
}

Screen& ScreenManager::current() const
{
    Screen* screen=hasDetail() ? details_.back() :
        (active_ ? tabs_[static_cast<int>(tab_)] : entry_);
    if(screen==nullptr)
    {
        throw AppError("The requested FASTagram screen was not registered");
    }
    return *screen;
}
