#pragma once

namespace ftg {
struct Tone { unsigned char r, g, b, a = 255; };
struct Palette {
    Tone backdrop, background, surface, input, border, text, muted, accent, hover, onAccent, danger;
};

class Theme {
public:
    static Theme& current();
    bool dark() const { return dark_; }
    void setDark(bool dark) { dark_ = dark; }
    const Palette& palette() const;
private:
    bool dark_ = false;
};
}
