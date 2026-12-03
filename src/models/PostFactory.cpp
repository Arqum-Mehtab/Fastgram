#include "PostFactory.h"
#include "PhotoPost.h"
#include "TextPost.h"
#include "CarouselPost.h"
#include "PollPost.h"
#include "NoticePost.h"
#include "LostFoundPost.h"
#include "core/Error.h"

Post* PostFactory::make(PostType type)
{
    switch(type)
    {
    case PostType::Photo:
        return new PhotoPost();
    case PostType::Text:
        return new TextPost();
    case PostType::Carousel:
        return new CarouselPost();
    case PostType::Poll:
        return new PollPost();
    case PostType::Notice:
        return new NoticePost();
    case PostType::LostFound:
        return new LostFoundPost();
    }
    throw DataError("Unknown post type tag");
}
