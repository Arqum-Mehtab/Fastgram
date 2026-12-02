#include "Slider.h"

void Slider::draw() const
{
    const Palette& p=Theme::current().palette();
    float center=bounds_.y+bounds_.height/2;
    float x=bounds_.x+8+(value_-min_)/(max_-min_)*(bounds_.width-16);
    Rectangle track={bounds_.x+8, center-2, bounds_.width-16, 4};
    DrawRectangleRounded(track, 1, 5, paint(p.border));
    Vector2 knob={x, center};
    DrawCircleV(knob, 7, paint(p.accent));
    if(hovered())
    {
        SetMouseCursor(MOUSE_CURSOR_POINTING_HAND);
    }
}

bool Slider::adjust(float& value) const
{
    if(!hovered() || !IsMouseButtonDown(MOUSE_BUTTON_LEFT))
    {
        return false;
    }
    float t=(GetMousePosition().x-bounds_.x-8)/(bounds_.width-16);
    if(t<0.f)
    {
        t=0.f;
    }
    if(t>1.f)
    {
        t=1.f;
    }
    value=min_+(max_-min_)*t;
    return value!=value_;
}
