#pragma once
#include "Post.h"
namespace ftg {
class CarouselPost final : public Post {
public:
    PostType type() const override { return PostType::Carousel; }
    const char* kind() const override { return "Carousel"; }
    const std::vector<std::string>& images() const override { return images_; }
    const std::string& operator[](std::size_t index) const { return images_.at(index); }
protected:
    bool needsCaption() const override { return false; }
    void setContent(const PostDraft& data) override;
    void writeContent(Writer& out) const override;
    void readContent(Reader& in) override;
private:
    std::vector<std::string> images_;
};
}
