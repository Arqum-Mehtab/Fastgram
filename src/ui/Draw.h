#pragma once
#include "ui/widgets/Widget.h"
#include <string>

void initializeDrawing(const std::string& fonts);
void releaseDrawing();
int textWidth(const char* text, int size);
void drawText(const char* text, int x, int y, int size, Color color);
void label(const std::string& text, Rectangle bounds, int size, Tone tone);
float paragraph(const std::string& text, Rectangle bounds, int size, Tone tone, bool draw=true);
void card(Rectangle bounds, Tone fill, Tone outline);
