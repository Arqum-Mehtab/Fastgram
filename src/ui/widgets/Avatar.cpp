#include "Avatar.h"
#include "ui/Draw.h"
#include <cctype>
namespace ftg {
void Avatar::draw() const {
    const auto& p = Theme::current().palette();
    const int size = static_cast<int>(bounds_.height * .43f);
    const Vector2 center{bounds_.x + bounds_.width / 2, bounds_.y + bounds_.height / 2};
    DrawCircleV(center, bounds_.width / 2, paint(p.hover));
    char initial[] = {'?', '\0'};
    if (!display_.empty()) initial[0] = static_cast<char>(std::toupper(static_cast<unsigned char>(display_[0])));
    drawText(initial, static_cast<int>(center.x) - textWidth(initial, size) / 2,
             static_cast<int>(center.y) - size / 2, size, paint(p.accent));
}
}
