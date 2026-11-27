#include "OwnedImage.h"
#include <utility>
namespace ftg {
OwnedImage::OwnedImage(const OwnedImage& source) : image_(source ? ImageCopy(source.image_) : Image{}) {}
OwnedImage& OwnedImage::operator=(const OwnedImage& source) {
    if (this != &source) *this = OwnedImage(source);
    return *this;
}
OwnedImage::OwnedImage(OwnedImage&& source) noexcept : image_(std::exchange(source.image_, {})) {}
OwnedImage& OwnedImage::operator=(OwnedImage&& source) noexcept {
    if (this == &source) return *this;
    if (image_.data) UnloadImage(image_);
    image_ = std::exchange(source.image_, {});
    return *this;
}
OwnedImage::~OwnedImage() { if (image_.data) UnloadImage(image_); }
}
