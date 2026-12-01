#include "PostFactory.h"
#include "CarouselPost.h"
#include "LostFoundPost.h"
#include "NoticePost.h"
#include "PhotoPost.h"
#include "PollPost.h"
#include "TextPost.h"
#include "core/Error.h"

using namespace std;

Post* PostFactory::make(PostType type) {
    switch (type) {
    case PostType::POST_PHOTO: return new PhotoPost();
    case PostType::POST_TEXT: return new TextPost();
    case PostType::POST_CAROUSEL: return new CarouselPost();
    case PostType::POST_POLL: return new PollPost();
    case PostType::POST_NOTICE: return new NoticePost();
    case PostType::POST_LOST_FOUND: return new LostFoundPost();
    }
    throw DataError("Unknown post type tag");
}
