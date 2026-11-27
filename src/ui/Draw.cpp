#include "Draw.h"
#include <fstream>
#include <cmath>
#include <sstream>
#include <vector>

namespace ftg {
namespace {
Font regular{};
Font bold{};
constexpr float spacing = .15f;
Font fontFor(int size) { return size >= 22 && bold.texture.id ? bold : regular; }
Font loadFont(const std::filesystem::path& path) {
    std::ifstream stream(path, std::ios::binary | std::ios::ate);
    const auto length = stream.tellg();
    if (length <= 0 || length > 4 * 1024 * 1024) return {};
    std::vector<unsigned char> bytes(static_cast<std::size_t>(length));
    stream.seekg(0);
    if (!stream.read(reinterpret_cast<char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()))) return {};
    std::vector<int> codes;
    for (int code = 32; code <= 383; ++code) codes.push_back(code);
    auto font = LoadFontFromMemory(".ttf", bytes.data(), static_cast<int>(bytes.size()), 48, codes.data(), static_cast<int>(codes.size()));
    if (font.texture.id == GetFontDefault().texture.id) return {};
    if (font.texture.id) SetTextureFilter(font.texture, TEXTURE_FILTER_BILINEAR);
    return font;
}
void drawLine(const std::string& text, Rectangle bounds, int size, Tone tone) {
    drawText(text.c_str(), static_cast<int>(bounds.x), static_cast<int>(bounds.y), size, paint(tone));
}
}
void initializeDrawing(const std::filesystem::path& fonts) {
    regular = loadFont(fonts / "DejaVuSans.ttf");
    bold = loadFont(fonts / "DejaVuSans-Bold.ttf");
}
void releaseDrawing() {
    if (regular.texture.id) UnloadFont(regular);
    if (bold.texture.id) UnloadFont(bold);
    regular = {};
    bold = {};
}
int textWidth(const char* text, int size) {
    const auto font = fontFor(size);
    return font.texture.id ? static_cast<int>(std::ceil(MeasureTextEx(font, text, static_cast<float>(size), spacing).x)) :
        MeasureText(text, size);
}
void drawText(const char* text, int x, int y, int size, Color color) {
    const auto font = fontFor(size);
    if (font.texture.id)
        DrawTextEx(font, text, {static_cast<float>(x), static_cast<float>(y)}, static_cast<float>(size), spacing, color);
    else DrawText(text, x, y, size, color);
}
void label(std::string_view text, Rectangle bounds, int size, Tone tone) {
    std::string line(text);
    if (const auto at = line.find_first_of("\r\n"); at != std::string::npos) line.erase(at);
    if (static_cast<float>(textWidth(line.c_str(), size)) > bounds.width) {
        const int dots = textWidth("...", size);
        while (!line.empty() && static_cast<float>(textWidth(line.c_str(), size) + dots) > bounds.width) {
            auto at = line.size() - 1;
            while (at && (static_cast<unsigned char>(line[at]) & 0xc0) == 0x80) --at;
            line.erase(at);
        }
        line += "...";
    }
    if (bounds.width >= 16) drawLine(line, bounds, size, tone);
}
float paragraph(std::string_view text, Rectangle bounds, int size, Tone tone, bool draw) {
    const float lineHeight = static_cast<float>(size + 6);
    float y = bounds.y;
    std::istringstream blocks{std::string(text)};
    std::string block;
    const auto fits = [&](const std::string& value) { return static_cast<float>(textWidth(value.c_str(), size)) <= bounds.width; };
    const auto flush = [&](const std::string& line) {
        if (draw && y + static_cast<float>(size) <= bounds.y + bounds.height)
            label(line, {bounds.x, y, bounds.width, lineHeight}, size, tone);
        y += lineHeight;
    };
    while (std::getline(blocks, block)) {
        std::istringstream words(block);
        std::string word, line;
        while (words >> word) {
            const auto combined = line.empty() ? word : line + ' ' + word;
            if (fits(combined)) { line = combined; continue; }
            if (!line.empty()) { flush(line); line.clear(); }
            for (std::size_t start = 0; start < word.size();) {
                std::size_t end = start + 1;
                while (end < word.size() && (static_cast<unsigned char>(word[end]) & 0xc0) == 0x80) ++end;
                const auto glyph = word.substr(start, end - start);
                if (!line.empty() && !fits(line + glyph)) { flush(line); line.clear(); }
                line += glyph;
                start = end;
            }
        }
        flush(line);
    }
    return y - bounds.y;
}
void card(Rectangle bounds, Tone fill, Tone outline) {
    DrawRectangleRounded(bounds, .24f, 10, paint(fill));
    DrawRectangleRoundedLinesEx(bounds, .24f, 10, 1.f, paint(outline));
}
}
