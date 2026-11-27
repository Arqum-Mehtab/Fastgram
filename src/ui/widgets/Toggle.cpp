#include "Toggle.h"
namespace ftg {
void Toggle::draw() const {
    const auto& p = Theme::current().palette();
    if (hovered()) SetMouseCursor(MOUSE_CURSOR_POINTING_HAND);
    DrawRectangleRounded(bounds_, 1, 12, paint(on_ ? p.accent : p.border));
    const float r = bounds_.height / 2;
    DrawCircleV({bounds_.x + (on_ ? bounds_.width - r : r), bounds_.y + r}, r - 3,
                paint(on_ ? p.onAccent : p.surface));
}
}
