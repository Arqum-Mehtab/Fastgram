#pragma once
#include <raylib.h>
#include <string>

class ScreenManager;

class Screen
{
public:
    explicit Screen(const std::string& title);
    virtual ~Screen()=default;
    const std::string& title() const
    {
        return title_;
    }
    virtual void draw(Rectangle content, ScreenManager& screens)=0;
private:
    std::string title_;
};
