#pragma once
#include <raylib.h>

enum class Icon
{
    Home,
    Search,
    Plus,
    Bell,
    User,
    Heart,
    Comment,
    Send,
    Pin,
    People,
    Gear,
    Back
};

void drawIcon(Icon icon, Vector2 center, float size, Color color);
