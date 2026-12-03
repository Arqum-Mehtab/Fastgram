#pragma once
#include "Post.h"

class CarouselPost final : public Post
{
public:
    PostType type() const override
    {
        return PostType::Carousel;
    }
    const char* kind() const override
    {
        return "Carousel";
    }
    const DynamicArray<std::string>& images() const override
    {
        return images_;
    }
    const std::string& operator[](int index) const
    {
        return images_[index];
    }
protected:
    bool needsCaption() const override
    {
        return false;
    }
    void setContent(const PostDraft& data) override;
    void writeContent(Writer& out) const override;
    void readContent(Reader& in) override;
private:
    DynamicArray<std::string> images_;
};
