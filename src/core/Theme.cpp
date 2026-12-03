#include "Theme.h"

Theme& Theme::current()
{
    static Theme theme;
    return theme;
}

const Palette& Theme::palette() const
{
    static const Palette light={
        {235,230,221}, {248,245,239}, {255,253,249}, {241,236,228},
        {214,205,192}, {30,26,22}, {112,102,90}, {138,102,52},
        {232,223,209}, {255,253,249}, {184,52,62}
    };
    static const Palette dark={
        {12,11,9}, {18,17,15}, {28,26,22}, {36,33,28},
        {66,59,50}, {243,237,226}, {168,159,145}, {230,210,174},
        {46,42,36}, {22,19,16}, {217,107,107}
    };
    return dark_ ? dark : light;
}
