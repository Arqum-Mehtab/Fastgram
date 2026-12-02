#include "Toggle.h"

void Toggle::draw() const
{
    const Palette& p=Theme::current().palette();
    if(hovered())
    {
        SetMouseCursor(MOUSE_CURSOR_POINTING_HAND);
    }
    DrawRectangleRounded(bounds_, 1, 12, paint(on_ ? p.accent : p.border));
    float r=bounds_.height/2;
    Vector2 center={bounds_.x+(on_ ? bounds_.width-r : r), bounds_.y+r};
    DrawCircleV(center, r-3, paint(on_ ? p.onAccent : p.surface));
}
