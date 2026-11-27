#include "Icon.h"

namespace ftg {
void drawIcon(Icon icon, Vector2 c, float size, Color color) {
    const auto at = [=](float x, float y) { return Vector2{c.x + x * size / 20, c.y + y * size / 20}; };
    const auto line = [&](float x1, float y1, float x2, float y2) { DrawLineEx(at(x1, y1), at(x2, y2), 1.6f, color); };
    const auto circle = [&](float x, float y, float r) { DrawCircleLinesV(at(x, y), r * size / 20, color); };
    switch (icon) {
    case Icon::Home:
        line(-8, -1, 0, -8); line(0, -8, 8, -1);
        line(-6, -2, -6, 8); line(-6, 8, 6, 8); line(6, 8, 6, -2);
        line(-1, 8, -1, 3); line(-1, 3, 2, 3); line(2, 3, 2, 8);
        break;
    case Icon::Search:
        circle(-2, -2, 5.9f); line(2.5f, 2.5f, 8, 8); break;
    case Icon::Plus:
        DrawRectangleRoundedLinesEx({c.x - size * .45f, c.y - size * .45f, size * .9f, size * .9f}, .34f, 8, 1.5f, color);
        line(-5, 0, 5, 0); line(0, -5, 0, 5); break;
    case Icon::Bell:
        line(-8, 5, 8, 5); line(-8, 5, -5, 1); line(8, 5, 5, 1); line(-5, 1, -5, -3); line(5, 1, 5, -3);
        line(-5, -3, -3, -6); line(-3, -6, 3, -6); line(3, -6, 5, -3); line(-2, 8, 2, 8); break;
    case Icon::User:
        circle(0, -4, 3.4f); line(-7, 8, -5, 3); line(-5, 3, 5, 3); line(5, 3, 7, 8); line(-7, 8, 7, 8); break;
    case Icon::Heart:
        line(-7, 1, 0, 8); line(0, 8, 7, 1); line(7, 1, 8, -4); line(8, -4, 4, -7);
        line(4, -7, 0, -4); line(0, -4, -4, -7); line(-4, -7, -8, -4); line(-8, -4, -7, 1); break;
    case Icon::Comment:
        DrawRectangleRoundedLinesEx({c.x - size * .41f, c.y - size * .37f, size * .82f, size * .63f}, .44f, 8, 1.5f, color);
        line(-4, 4, -5, 8); line(-5, 8, 1, 5); break;
    case Icon::Send:
        line(-8, -5, 8, -8); line(8, -8, 4, 8); line(4, 8, -1, 1); line(-1, 1, -8, -5); line(-1, 1, 8, -8); break;
    case Icon::Pin:
        circle(0, -3, 5); line(0, 2, 0, 9); line(-4, -1, 0, 4); line(4, -1, 0, 4); break;
    case Icon::People:
        circle(-4, -4, 2.8f); circle(4, -4, 2.8f); line(-8, 7, -7, 2); line(-7, 2, 7, 2); line(7, 2, 8, 7); break;
    case Icon::Gear:
        circle(0, 0, 6); circle(0, 0, 2); line(0, -9, 0, -6); line(0, 9, 0, 6);
        line(-9, 0, -6, 0); line(9, 0, 6, 0); break;
    case Icon::Back:
        line(-6, 0, 6, 0); line(-6, 0, -1, -5); line(-6, 0, -1, 5); break;
    }
}
}
