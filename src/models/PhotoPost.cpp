#include "PhotoPost.h"
#include "core/Error.h"
#include "core/Reader.h"
#include "core/Writer.h"
#include <cstddef>
#include <cstdint>
#include <string>

using namespace std;

PhotoPost::~PhotoPost() {
    delete[] images_;
}

PhotoPost::PhotoPost(const PhotoPost& other)
    : Post(other) {
    if (other.imageCount_ > 0) {
        images_ = new string[other.imageCount_];
        imageCount_ = other.imageCount_;
        for (size_t i = 0; i < imageCount_; ++i) {
            images_[i] = other.images_[i];
        }
    }
}

PhotoPost& PhotoPost::operator=(const PhotoPost& other) {
    if (this == &other) {
        return *this;
    }
    Post::operator=(other);
    string* copied = other.imageCount_ > 0 ? new string[other.imageCount_] : nullptr;
    for (size_t i = 0; i < other.imageCount_; ++i) {
        copied[i] = other.images_[i];
    }
    delete[] images_;
    images_ = copied;
    imageCount_ = other.imageCount_;
    return *this;
}

void PhotoPost::setContent(const PostDraft& data) {
    if (data.imageCount != 1 || !data.images) {
        throw RuleError("Choose one image for a photo post.");
    }
    for (size_t i = 0; i < data.imageCount; ++i) {
        validateImage(data.images[i]);
    }
    string* nextImages = new string[data.imageCount];
    for (size_t i = 0; i < data.imageCount; ++i) {
        nextImages[i] = data.images[i];
    }
    delete[] images_;
    images_ = nextImages;
    imageCount_ = data.imageCount;
}

void PhotoPost::writeContent(Writer& out) const {
    out.number(static_cast<uint32_t>(imageCount_));
    for (size_t i = 0; i < imageCount_; ++i) {
        out.text(images_[i]);
    }
}

void PhotoPost::readContent(Reader& in) {
    const uint32_t count = in.count(1);
    string* loadedImages = count > 0 ? new string[count] : nullptr;
    try {
        for (uint32_t i = 0; i < count; ++i) {
            loadedImages[i] = in.text(150);
        }
        PostDraft data;
        data.images = loadedImages;
        data.imageCount = count;
        setContent(data);
    }
    catch (...) {
        delete[] loadedImages;
        throw;
    }
    delete[] loadedImages;
}