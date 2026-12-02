#pragma once
#include "Widget.h"
#include <string>

class Modal final : public Widget
{
public:
    typedef void (*ConfirmFn)(void* context);

    Modal() : Widget({}) {}
    void open(const std::string& title, const std::string& message, ConfirmFn confirm=nullptr, void* context=nullptr);
    void close();
    bool visible() const
    {
        return visible_;
    }
    void place(Rectangle bounds)
    {
        bounds_=bounds;
    }
    void draw() const override;
    void update();
private:
    Rectangle panel() const;
    std::string title_;
    std::string message_;
    ConfirmFn confirm_=nullptr;
    void* context_=nullptr;
    bool visible_=false;
};
