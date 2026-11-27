#pragma once
#include "ui/widgets/Widget.h"
#include <filesystem>
#include <string>
#include <string_view>

namespace ftg {
void initializeDrawing(const std::filesystem::path& fonts);
void releaseDrawing();
int textWidth(const char* text, int size);
void drawText(const char* text, int x, int y, int size, Color color);
void label(std::string_view text, Rectangle bounds, int size, Tone tone);
float paragraph(std::string_view text, Rectangle bounds, int size, Tone tone, bool draw = true);
void card(Rectangle bounds, Tone fill, Tone outline);
}
