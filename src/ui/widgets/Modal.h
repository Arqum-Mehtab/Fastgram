#pragma once
#include "Widget.h"
#include <functional>
#include <string>

namespace ftg {
class Modal final : public Widget {
public:
    Modal() : Widget({}) {}
    void open(std::string title, std::string message, std::function<void()> confirm = {});
    void close();
    bool visible() const { return visible_; }
    void place(Rectangle bounds) { bounds_ = bounds; }
    void draw() const override;
    void update();
private:
    Rectangle panel() const;
    std::string title_, message_;
    std::function<void()> confirm_;
    bool visible_ = false;
};
}
