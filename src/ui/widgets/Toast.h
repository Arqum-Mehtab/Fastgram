#pragma once
#include "Widget.h"
#include <string>

class Toast final : public Widget
{
public:
    typedef void (*UndoFn)(void* context);

    Toast() : Widget({}) {}
    void show(const std::string& message, double seconds=3.5, UndoFn undo=nullptr, void* context=nullptr);
    void place(Rectangle bounds)
    {
        bounds_=bounds;
    }
    bool visible() const;
    void draw() const override;
    void update();
private:
    std::string message_;
    double expires_=0;
    UndoFn undo_=nullptr;
    void* context_=nullptr;
};
