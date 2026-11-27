#pragma once
#include "OwnedImage.h"

namespace ftg {
enum class FilterKind { Grayscale, Brightness, Contrast, Blur };
class ImageFilter {
public:
    ImageFilter(FilterKind kind, float strength) : kind_(kind), strength_(strength) {}
    void operator()(OwnedImage& image) const;
private:
    FilterKind kind_;
    float strength_;
};
}
