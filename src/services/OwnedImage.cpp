#include "OwnedImage.h"

OwnedImage::OwnedImage(const OwnedImage& source) : image_{}
{
    if(source)
    {
        image_=ImageCopy(source.image_);
    }
}

OwnedImage& OwnedImage::operator=(const OwnedImage& source)
{
    if(this==&source)
    {
        return *this;
    }
    if(image_.data!=nullptr)
    {
        UnloadImage(image_);
    }
    image_=source ? ImageCopy(source.image_) : Image{};
    return *this;
}

OwnedImage::OwnedImage(OwnedImage&& source) noexcept : image_(source.image_)
{
    source.image_=Image{};
}

OwnedImage& OwnedImage::operator=(OwnedImage&& source) noexcept
{
    if(this==&source)
    {
        return *this;
    }
    if(image_.data!=nullptr)
    {
        UnloadImage(image_);
    }
    image_=source.image_;
    source.image_=Image{};
    return *this;
}

OwnedImage::~OwnedImage()
{
    if(image_.data!=nullptr)
    {
        UnloadImage(image_);
    }
}
