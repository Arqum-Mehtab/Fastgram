#include "Button.h"
#include "ui/Draw.h"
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
    const int size = bounds_.width >= 100.f ? 16 : 14;
    const auto labelWidth = static_cast<float>(textWidth(label_.c_str(), size));
    const auto left = std::max(6.f, (bounds_.width - labelWidth) / 2);
    label(label_, {bounds_.x + left, bounds_.y + (bounds_.height - static_cast<float>(size)) / 2,
                   bounds_.width - left - 6, bounds_.height}, size, primary_ ? p.onAccent : p.text);
}

bool Button::clicked() const { return hovered() && IsMouseButtonPressed(MOUSE_BUTTON_LEFT); }
}
