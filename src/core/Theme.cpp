#include "Theme.h"

namespace ftg {
Theme& Theme::current() {
    static Theme theme;
    return theme;
}

const Palette& Theme::palette() const {
    static const Palette light{
        {222,232,228}, {246,249,246}, {255,255,255}, {236,243,239},
        {210,223,215}, {20,45,35}, {73,102,87}, {18,104,77},
        {206,234,219}, {255,255,255}, {184,52,62}
    };
    static const Palette dark{
        {11,21,17}, {19,32,26}, {26,43,34}, {34,55,44},
        {55,77,64}, {235,249,240}, {167,193,178}, {124,222,169},
        {42,77,60}, {13,37,26}, {255,139,145}
    };
    return dark_ ? dark : light;
}
}
