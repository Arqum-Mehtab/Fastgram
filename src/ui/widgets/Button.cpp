#include "Button.h"
#include "ui/Draw.h"

Button::Button(Rectangle bounds, const std::string& label, bool primary)
    : Widget(bounds), label_(label), primary_(primary)
{
}

void Button::draw() const
{
    const Palette& p=Theme::current().palette();
    bool over=hovered();
    if(over)
    {
        SetMouseCursor(MOUSE_CURSOR_POINTING_HAND);
    }
    DrawRectangleRounded(bounds_, 0.36f, 8, paint(primary_ ? p.accent : (over ? p.hover : p.input)));
    int size=bounds_.width>=100.f ? 16 : 14;
    float labelWidth=static_cast<float>(textWidth(label_.c_str(), size));
    float left=(bounds_.width-labelWidth)/2;
    if(left<6.f)
    {
        left=6.f;
    }
    Rectangle rect={bounds_.x+left, bounds_.y+(bounds_.height-static_cast<float>(size))/2,
        bounds_.width-left-6, bounds_.height};
    label(label_, rect, size, primary_ ? p.onAccent : p.text);
}

bool Button::clicked() const
{
    return hovered() && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}
