#include "Icon.h"

static Vector2 iconPoint(Vector2 c, float size, float x, float y)
{
    Vector2 p={c.x+x*size/20, c.y+y*size/20};
    return p;
}

static void iconLine(Vector2 c, float size, Color color, float x1, float y1, float x2, float y2)
{
    DrawLineEx(iconPoint(c, size, x1, y1), iconPoint(c, size, x2, y2), 1.6f, color);
}

static void iconCircle(Vector2 c, float size, Color color, float x, float y, float r)
{
    DrawCircleLinesV(iconPoint(c, size, x, y), r*size/20, color);
}

void drawIcon(Icon icon, Vector2 c, float size, Color color)
{
    switch(icon)
    {
    case Icon::Home:
        iconLine(c, size, color, -8, -1, 0, -8);
        iconLine(c, size, color, 0, -8, 8, -1);
        iconLine(c, size, color, -6, -2, -6, 8);
        iconLine(c, size, color, -6, 8, 6, 8);
        iconLine(c, size, color, 6, 8, 6, -2);
        iconLine(c, size, color, -1, 8, -1, 3);
        iconLine(c, size, color, -1, 3, 2, 3);
        iconLine(c, size, color, 2, 3, 2, 8);
        break;
    case Icon::Search:
        iconCircle(c, size, color, -2, -2, 5.9f);
        iconLine(c, size, color, 2.5f, 2.5f, 8, 8);
        break;
    case Icon::Plus:
        {
            Rectangle r={c.x-size*.45f, c.y-size*.45f, size*.9f, size*.9f};
            DrawRectangleRoundedLinesEx(r, .34f, 8, 1.5f, color);
            iconLine(c, size, color, -5, 0, 5, 0);
            iconLine(c, size, color, 0, -5, 0, 5);
        }
        break;
    case Icon::Bell:
        iconLine(c, size, color, -8, 5, 8, 5);
        iconLine(c, size, color, -8, 5, -5, 1);
        iconLine(c, size, color, 8, 5, 5, 1);
        iconLine(c, size, color, -5, 1, -5, -3);
        iconLine(c, size, color, 5, 1, 5, -3);
        iconLine(c, size, color, -5, -3, -3, -6);
        iconLine(c, size, color, -3, -6, 3, -6);
        iconLine(c, size, color, 3, -6, 5, -3);
        iconLine(c, size, color, -2, 8, 2, 8);
        break;
    case Icon::User:
        iconCircle(c, size, color, 0, -4, 3.4f);
        iconLine(c, size, color, -7, 8, -5, 3);
        iconLine(c, size, color, -5, 3, 5, 3);
        iconLine(c, size, color, 5, 3, 7, 8);
        iconLine(c, size, color, -7, 8, 7, 8);
        break;
    case Icon::Heart:
        iconLine(c, size, color, -7, 1, 0, 8);
        iconLine(c, size, color, 0, 8, 7, 1);
        iconLine(c, size, color, 7, 1, 8, -4);
        iconLine(c, size, color, 8, -4, 4, -7);
        iconLine(c, size, color, 4, -7, 0, -4);
        iconLine(c, size, color, 0, -4, -4, -7);
        iconLine(c, size, color, -4, -7, -8, -4);
        iconLine(c, size, color, -8, -4, -7, 1);
        break;
    case Icon::Comment:
        {
            Rectangle r={c.x-size*.41f, c.y-size*.37f, size*.82f, size*.63f};
            DrawRectangleRoundedLinesEx(r, .44f, 8, 1.5f, color);
            iconLine(c, size, color, -4, 4, -5, 8);
            iconLine(c, size, color, -5, 8, 1, 5);
        }
        break;
    case Icon::Send:
        iconLine(c, size, color, -8, -5, 8, -8);
        iconLine(c, size, color, 8, -8, 4, 8);
        iconLine(c, size, color, 4, 8, -1, 1);
        iconLine(c, size, color, -1, 1, -8, -5);
        iconLine(c, size, color, -1, 1, 8, -8);
        break;
    case Icon::Pin:
        iconCircle(c, size, color, 0, -3, 5);
        iconLine(c, size, color, 0, 2, 0, 9);
        iconLine(c, size, color, -4, -1, 0, 4);
        iconLine(c, size, color, 4, -1, 0, 4);
        break;
    case Icon::People:
        iconCircle(c, size, color, -4, -4, 2.8f);
        iconCircle(c, size, color, 4, -4, 2.8f);
        iconLine(c, size, color, -8, 7, -7, 2);
        iconLine(c, size, color, -7, 2, 7, 2);
        iconLine(c, size, color, 7, 2, 8, 7);
        break;
    case Icon::Gear:
        iconCircle(c, size, color, 0, 0, 6);
        iconCircle(c, size, color, 0, 0, 2);
        iconLine(c, size, color, 0, -9, 0, -6);
        iconLine(c, size, color, 0, 9, 0, 6);
        iconLine(c, size, color, -9, 0, -6, 0);
        iconLine(c, size, color, 9, 0, 6, 0);
        break;
    case Icon::Back:
        iconLine(c, size, color, -6, 0, 6, 0);
        iconLine(c, size, color, -6, 0, -1, -5);
        iconLine(c, size, color, -6, 0, -1, 5);
        break;
    }
}
