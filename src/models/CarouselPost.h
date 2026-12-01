#pragma once
#include "Post.h"
#include <cstring>
#include <stdexcept>
using namespace std;

class CarouselPost final : public Post
{
public:
    ~CarouselPost() override;
    CarouselPost() = default;
    CarouselPost(const CarouselPost& otherPost);
    CarouselPost& operator=(const CarouselPost& otherPost);

    PostType type() const override
    {
        return POST_CAROUSEL;
    }
    const char* kind() const override
    {
        return "Carousel";
    }
    const string* images(size_t& count) const override
    {
        count = slideImageCount;
        return slideImageKeys;
    }
    const string& operator[](size_t slideIndex) const
    {
        if (slideIndex >= slideImageCount || slideImageKeys == nullptr)
        {
            throw out_of_range("Carousel slide index out of range.");
        }
        return slideImageKeys[slideIndex];
    }

protected:
    bool needsCaption() const override
    {
        return false;
    }
    void setContent(const PostDraft& draftData) override;
    void writeContent(Writer& outputWriter) const override;
    void readContent(Reader& inputReader) override;

private:
    string* slideImageKeys = nullptr;
    size_t slideImageCount = 0;
};