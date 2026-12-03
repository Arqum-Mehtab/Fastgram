#pragma once
#include "services/ImageFilter.h"
#include "services/ImageStore.h"
#include "ui/Page.h"
#include <string>

class ImageEditor
{
public:
    ImageEditor()=default;
    ~ImageEditor();
    ImageEditor(ImageEditor&& source) noexcept;
    ImageEditor& operator=(ImageEditor&& source) noexcept;
    ImageEditor(const ImageEditor&)=delete;
    ImageEditor& operator=(const ImageEditor&)=delete;
    void open(const std::string& file);
    void clear();
    void draw(Page& page);
    OwnedImage render(int maxSide) const;
    bool loaded() const
    {
        return static_cast<bool>(source_);
    }
    const std::string& filename() const
    {
        return name_;
    }
private:
    OwnedImage source_;
    Texture2D preview_{};
    std::string name_;
    float x_=.5f;
    float y_=.5f;
    float size_=1;
    float strengths_[4]={0.f, 0.f, 0.f, 0.f};
    bool stale_=true;
};
