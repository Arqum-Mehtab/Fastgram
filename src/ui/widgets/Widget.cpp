#include "Widget.h"

namespace ftg {
Color paint(Tone tone) { return {tone.r, tone.g, tone.b, tone.a}; }
bool Widget::hit(Vector2 position) const {
    return allowed_ && CheckCollisionPointRec(position, bounds_);
}
bool Widget::hovered() const { return hit(GetMousePosition()); }
}
