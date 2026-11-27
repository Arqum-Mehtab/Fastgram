#include "TextBox.h"
#include "ui/Draw.h"
#include "core/TextParser.h"
#include <algorithm>
#include <string_view>

namespace ftg {
TextBox::TextBox(Rectangle bounds, std::string& value, std::string placeholder,
                 std::size_t limit, bool secret, bool focused)
    : Widget(bounds), value_(value), placeholder_(std::move(placeholder)), limit_(limit),
      secret_(secret), focused_(focused) {}

void TextBox::edit(const std::vector<int>& keys, bool& selected) {
    if (!focused_) return;
    const auto pressed = [&](int key) { return std::find(keys.begin(), keys.end(), key) != keys.end(); };
    const bool control = IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL) ||
        pressed(KEY_LEFT_CONTROL) || pressed(KEY_RIGHT_CONTROL);
    if (control && pressed(KEY_A)) selected = true;
    if ((pressed(KEY_BACKSPACE) || IsKeyPressedRepeat(KEY_BACKSPACE) || pressed(KEY_DELETE)) && selected) {
        value_.clear();
        selected = false;
    } else if ((pressed(KEY_BACKSPACE) || IsKeyPressedRepeat(KEY_BACKSPACE)) && !value_.empty()) {
        auto end = value_.size() - 1;
        while (end && (static_cast<unsigned char>(value_[end]) & 0xc0) == 0x80) --end;
        value_.erase(end);
    }
    const auto insert = [&](int code) {
        if (code < 32 || code == 127) return;
        if (selected) { value_.clear(); selected = false; }
        if (textLength(value_) >= limit_) return;
        int bytes = 0;
        const char* utf8 = CodepointToUTF8(code, &bytes);
        value_.append(utf8, static_cast<std::size_t>(bytes));
    };
    if (control && pressed(KEY_V)) {
        if (const auto* clipboard = GetClipboardText()) {
            for (std::string_view remaining(clipboard); !remaining.empty();) {
                int bytes = 0;
                const int code = GetCodepoint(remaining.data(), &bytes);
                if (bytes <= 0 || static_cast<std::size_t>(bytes) > remaining.size()) break;
                insert(code);
                remaining.remove_prefix(bytes);
            }
        }
    }
    for (int code = GetCharPressed(); code; code = GetCharPressed()) {
        if (!control) insert(code);
    }
}
void TextBox::draw() const {
    const auto& p = Theme::current().palette();
    if (hovered()) SetMouseCursor(MOUSE_CURSOR_IBEAM);
    DrawRectangleRounded(bounds_, 0.32f, 8, paint(p.input));
    DrawRectangleRoundedLinesEx(bounds_, 0.32f, 8, focused_ ? 1.8f : 1.f, paint(focused_ ? p.accent : p.border));
    std::string visible = value_.empty() ? placeholder_ : (secret_ ? std::string(textLength(value_), '*') : value_);
    constexpr int font = 18;
    const float available = bounds_.width - 27.f;
    while (!visible.empty() && static_cast<float>(textWidth(visible.c_str(), font)) > available) {
        if (value_.empty()) { visible.pop_back(); continue; }
        std::size_t next = 1;
        while (next < visible.size() && (static_cast<unsigned char>(visible[next]) & 0xc0) == 0x80) ++next;
        visible.erase(0, next);
    }
    const int x = static_cast<int>(bounds_.x + 13.f);
    const int y = static_cast<int>(bounds_.y + (bounds_.height - font) / 2);
    drawText(visible.c_str(), x, y, font, paint(value_.empty() ? p.muted : p.text));
    if (focused_ && static_cast<int>(GetTime() * 2) % 2 == 0) {
        const int caret = x + (value_.empty() ? 0 : textWidth(visible.c_str(), font) + 2);
        DrawLine(caret, y, caret, y + font, paint(p.accent));
    }
}
}
