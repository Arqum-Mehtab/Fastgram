#include "Widget.h"

Color paint(Tone tone)
{
    Color c;
    c.r=tone.r;
    c.g=tone.g;
    c.b=tone.b;
    c.a=tone.a;
    return c;
}

bool Widget::hit(Vector2 position) const
{
    return allowed_ && CheckCollisionPointRec(position, bounds_);
}

bool Widget::hovered() const
{
    return hit(GetMousePosition());
}
