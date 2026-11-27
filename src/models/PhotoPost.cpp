#include "PhotoPost.h"
#include "core/Error.h"
#include "core/Reader.h"
#include "core/Writer.h"
namespace ftg {
void PhotoPost::setContent(const PostDraft& data) {
    if (data.images.size() != 1)
        throw RuleError("Choose one image for a photo post.");
    for (const auto& image : data.images) validateImage(image);
    images_ = data.images;
}
void PhotoPost::writeContent(Writer& out) const {
    out.number(static_cast<std::uint32_t>(images_.size()));
    for (const auto& image : images_) out.text(image);
}
void PhotoPost::readContent(Reader& in) {
    PostDraft data;
    const auto count = in.count(1);
    for (std::uint32_t i = 0; i < count; ++i) data.images.push_back(in.text(150));
    setContent(data);
}
}
