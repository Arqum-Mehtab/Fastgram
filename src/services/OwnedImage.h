#pragma once
#include <raylib.h>

class OwnedImage
{
public:
    OwnedImage()=default;
    explicit OwnedImage(Image image) : image_(image) {}
    OwnedImage(const OwnedImage& source);
    OwnedImage& operator=(const OwnedImage& source);
    OwnedImage(OwnedImage&& source) noexcept;
    OwnedImage& operator=(OwnedImage&& source) noexcept;
    ~OwnedImage();
    Image& get()
    {
        return image_;
    }
    const Image& get() const
    {
        return image_;
    }
    explicit operator bool() const
    {
        return image_.data!=nullptr;
    }
private:
    Image image_{};
};
