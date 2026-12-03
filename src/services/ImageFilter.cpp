#include "ImageFilter.h"

static unsigned char roundByte(float v)
{
    int r=static_cast<int>(v+0.5f);
    if(r<0)
    {
        r=0;
    }
    if(r>255)
    {
        r=255;
    }
    return static_cast<unsigned char>(r);
}

void ImageFilter::operator()(OwnedImage& owned) const
{
    Image& image=owned.get();
    float absStrength=strength_<0.f ? -strength_ : strength_;
    if(!owned || absStrength<.005f)
    {
        return;
    }
    float value=strength_;
    if(value<-1.f)
    {
        value=-1.f;
    }
    if(value>1.f)
    {
        value=1.f;
    }
    switch(kind_)
    {
    case FilterKind::Brightness:
        ImageColorBrightness(&image, static_cast<int>(value*100));
        break;
    case FilterKind::Contrast:
        ImageColorContrast(&image, static_cast<int>(value*85));
        break;
    case FilterKind::Blur:
        if(value>0)
        {
            int radius=static_cast<int>(value*13);
            if(radius<1)
            {
                radius=1;
            }
            ImageBlurGaussian(&image, radius);
        }
        break;
    case FilterKind::Grayscale:
        ImageFormat(&image, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
        Color* pixels=static_cast<Color*>(image.data);
        if(pixels!=nullptr)
        {
            for(int i=0;i<image.width*image.height;i++)
            {
                Color& p=pixels[i];
                float gray=.2126f*p.r+.7152f*p.g+.0722f*p.b;
                p.r=roundByte(p.r+(gray-p.r)*value);
                p.g=roundByte(p.g+(gray-p.g)*value);
                p.b=roundByte(p.b+(gray-p.b)*value);
            }
        }
        break;
    }
}
