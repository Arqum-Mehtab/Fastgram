#include "Button.h"
#include <algorithm>
#include <utility>

namespace ftg {
Button::Button(Rectangle bounds, std::string label, bool primary)
    : Widget(bounds), label_(std::move(label)), primary_(primary) {}

void Button::draw() const {
    const auto& p = Theme::current().palette();
    const bool over = hovered();
    if (over) SetMouseCursor(MOUSE_CURSOR_POINTING_HAND);
    DrawRectangleRounded(bounds_, 0.36f, 8, paint(primary_ ? p.accent : (over ? p.hover : p.input)));
    constexpr int size = 16;
    const float labelWidth = static_cast<float>(MeasureText(label_.c_str(), size));
    DrawText(label_.c_str(), static_cast<int>(bounds_.x + std::max(4.f, (bounds_.width - labelWidth) / 2)),
             static_cast<int>(bounds_.y + (bounds_.height - size) / 2), size,
             paint(primary_ ? p.onAccent : p.text));
}

bool Button::clicked() const { return hovered() && IsMouseButtonPressed(MOUSE_BUTTON_LEFT); }
}
