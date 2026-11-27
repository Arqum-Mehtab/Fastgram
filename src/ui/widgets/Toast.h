#pragma once
#include "Widget.h"
#include <functional>
#include <string>

namespace ftg {
class Toast final : public Widget {
public:
    Toast() : Widget({}) {}
    void show(std::string message, double seconds = 3.5, std::function<void()> undo = {});
    void place(Rectangle bounds) { bounds_ = bounds; }
    bool visible() const;
    void draw() const override;
    void update();
private:
    std::string message_;
    double expires_ = 0;
    std::function<void()> undo_;
};
}
