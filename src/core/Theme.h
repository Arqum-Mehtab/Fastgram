#pragma once

struct Tone
{
    unsigned char r;
    unsigned char g;
    unsigned char b;
    unsigned char a=255;
};

struct Palette
{
    Tone backdrop;
    Tone background;
    Tone surface;
    Tone input;
    Tone border;
    Tone text;
    Tone muted;
    Tone accent;
    Tone hover;
    Tone onAccent;
    Tone danger;
};

class Theme
{
public:
    static Theme& current();
    bool dark() const
    {
        return dark_;
    }
    void setDark(bool dark)
    {
        dark_=dark;
    }
    const Palette& palette() const;
private:
    bool dark_=false;
};
