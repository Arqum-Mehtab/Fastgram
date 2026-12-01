#include "CarouselPost.h"
#include "core/Error.h"
#include "core/Reader.h"
#include "core/Writer.h"
#include <cstdint>
#include <string>
using namespace std;

CarouselPost::~CarouselPost()
{
    delete[] slideImageKeys;
    slideImageKeys = nullptr;
    slideImageCount = 0;
}

CarouselPost::CarouselPost(const CarouselPost& otherPost)
{
    if (otherPost.slideImageCount > 0 && otherPost.slideImageKeys != nullptr)
    {
        string* copiedKeys = new string[otherPost.slideImageCount];
        for (size_t i = 0; i < otherPost.slideImageCount; ++i)
        {
            copiedKeys[i] = otherPost.slideImageKeys[i];
        }
        slideImageKeys = copiedKeys;
        slideImageCount = otherPost.slideImageCount;
    }
}

CarouselPost& CarouselPost::operator=(const CarouselPost& otherPost)
{
    if (this == &otherPost) {
        return *this;
    }

    string* copiedKeys = nullptr;
    if (otherPost.slideImageCount > 0 && otherPost.slideImageKeys != nullptr)
    {
        copiedKeys = new string[otherPost.slideImageCount];
        for (size_t i = 0; i < otherPost.slideImageCount; ++i)
        {
            copiedKeys[i] = otherPost.slideImageKeys[i];
        }
    }

    delete[] slideImageKeys;
    slideImageKeys = copiedKeys;
    slideImageCount = otherPost.slideImageCount;
    return *this;
}

void CarouselPost::setContent(const PostDraft& draftData)
{
    if (draftData.imageCount < 2 || draftData.imageCount > 5 || draftData.images == nullptr)
    {
        throw RuleError("Choose two to five images for a carousel.");
    }
    for (size_t i = 0; i < draftData.imageCount; ++i)
    {
        validateImage(draftData.images[i]);
    }

    string* newKeys = new string[draftData.imageCount];
    for (size_t i = 0; i < draftData.imageCount; ++i)
    {
        newKeys[i] = draftData.images[i];
    }

    delete[] slideImageKeys;
    slideImageKeys = newKeys;
    slideImageCount = draftData.imageCount;
}

void CarouselPost::writeContent(Writer& outputWriter) const
{
    outputWriter.number(static_cast<uint32_t>(slideImageCount));
    for (size_t i = 0; i < slideImageCount; ++i)
    {
        outputWriter.text(slideImageKeys[i]);
    }
}

void CarouselPost::readContent(Reader& inputReader)
{
    const uint32_t count = inputReader.count(5);
    string* loadedKeys = nullptr;
    if (count > 0)
    {
        loadedKeys = new string[count];
        for (uint32_t i = 0; i < count; ++i)
        {
            loadedKeys[i] = inputReader.text(150);
        }
    }

    PostDraft loadedDraft;
    loadedDraft.images = loadedKeys;
    loadedDraft.imageCount = count;

    setContent(loadedDraft);
    delete[] loadedKeys;
}