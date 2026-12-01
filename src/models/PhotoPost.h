#pragma once
#include "Post.h"
#include <cstddef>
#include <string>

using namespace std;

class PhotoPost final : public Post {
public:
    PhotoPost() = default;
    ~PhotoPost() override;
    PhotoPost(const PhotoPost& other);
    PhotoPost& operator=(const PhotoPost& other);

    PostType type() const override { return PostType::POST_PHOTO; }
    const char* kind() const override { return "Photo"; }
    const string* images(size_t& count) const override {
        count = imageCount_;
        return images_;
    }

protected:
    bool needsCaption() const override { return false; }
    void setContent(const PostDraft& data) override;
    void writeContent(Writer& out) const override;
    void readContent(Reader& in) override;

private:
    string* images_ = nullptr;
    size_t imageCount_ = 0;
};