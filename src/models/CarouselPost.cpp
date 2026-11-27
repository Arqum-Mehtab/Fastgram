#include "CarouselPost.h"
#include "core/Error.h"
#include "core/Reader.h"
#include "core/Writer.h"
namespace ftg {
void CarouselPost::setContent(const PostDraft& data) {
    if (data.images.size() < 2 || data.images.size() > 5)
        throw RuleError("Choose two to five images for a carousel.");
    for (const auto& image : data.images) validateImage(image);
    images_ = data.images;
}
void CarouselPost::writeContent(Writer& out) const {
    out.number(static_cast<std::uint32_t>(images_.size()));
    for (const auto& image : images_) out.text(image);
}
void CarouselPost::readContent(Reader& in) {
    PostDraft data;
    const auto count = in.count(5);
    for (std::uint32_t i = 0; i < count; ++i) data.images.push_back(in.text(150));
    setContent(data);
}
}
