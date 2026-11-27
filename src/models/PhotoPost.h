#pragma once
#include "Post.h"
namespace ftg {
class PhotoPost final : public Post {
public:
    PostType type() const override { return PostType::Photo; }
    const char* kind() const override { return "Photo"; }
    const std::vector<std::string>& images() const override { return images_; }
protected:
    bool needsCaption() const override { return false; }
    void setContent(const PostDraft& data) override;
    void writeContent(Writer& out) const override;
    void readContent(Reader& in) override;
private:
    std::vector<std::string> images_;
};
}
