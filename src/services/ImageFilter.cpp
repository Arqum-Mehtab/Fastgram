#include "ImageFilter.h"
#include <algorithm>
#include <cmath>
namespace ftg {
void ImageFilter::operator()(OwnedImage& owned) const {
    auto& image = owned.get();
    if (!owned || std::abs(strength_) < .005f) return;
    const float value = std::clamp(strength_, -1.f, 1.f);
    switch (kind_) {
    case FilterKind::Brightness: ImageColorBrightness(&image, static_cast<int>(value * 100)); break;
    case FilterKind::Contrast: ImageColorContrast(&image, static_cast<int>(value * 85)); break;
    case FilterKind::Blur: if (value > 0) ImageBlurGaussian(&image, std::max(1, static_cast<int>(value * 13))); break;
    case FilterKind::Grayscale:
        ImageFormat(&image, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
        if (auto* pixels = static_cast<Color*>(image.data)) {
            for (int i = 0; i < image.width * image.height; ++i) {
                auto& p = pixels[i];
                const float gray = .2126f * p.r + .7152f * p.g + .0722f * p.b;
                p.r = static_cast<unsigned char>(std::round(p.r + (gray - p.r) * value));
                p.g = static_cast<unsigned char>(std::round(p.g + (gray - p.g) * value));
                p.b = static_cast<unsigned char>(std::round(p.b + (gray - p.b) * value));
            }
        }
        break;
    }
}
}
