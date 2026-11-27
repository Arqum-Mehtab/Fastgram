#include "Slider.h"
#include <algorithm>
namespace ftg {
void Slider::draw() const {
    const auto& p = Theme::current().palette();
    const float center = bounds_.y + bounds_.height / 2;
    const float x = bounds_.x + 8 + (value_ - min_) / (max_ - min_) * (bounds_.width - 16);
    DrawRectangleRounded({bounds_.x + 8, center - 2, bounds_.width - 16, 4}, 1, 5, paint(p.border));
    DrawCircleV({x, center}, 7, paint(p.accent));
    if (hovered()) SetMouseCursor(MOUSE_CURSOR_POINTING_HAND);
}
bool Slider::adjust(float& value) const {
    if (!hovered() || !IsMouseButtonDown(MOUSE_BUTTON_LEFT)) return false;
    value = min_ + (max_ - min_) * std::clamp((GetMousePosition().x - bounds_.x - 8) / (bounds_.width - 16), 0.f, 1.f);
    return value != value_;
}
}
