#include "PostFactory.h"
#include "PhotoPost.h"
#include "TextPost.h"
#include "CarouselPost.h"
#include "PollPost.h"
#include "NoticePost.h"
#include "LostFoundPost.h"
#include "core/Error.h"
namespace ftg {
std::unique_ptr<Post> PostFactory::make(PostType type) {
    switch (type) {
    case PostType::Photo: return std::make_unique<PhotoPost>();
    case PostType::Text: return std::make_unique<TextPost>();
    case PostType::Carousel: return std::make_unique<CarouselPost>();
    case PostType::Poll: return std::make_unique<PollPost>();
    case PostType::Notice: return std::make_unique<NoticePost>();
    case PostType::LostFound: return std::make_unique<LostFoundPost>();
    }
    throw DataError("Unknown post type tag");
}
}
