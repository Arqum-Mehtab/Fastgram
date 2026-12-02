#include "FeedOrder.h"

bool FeedOrder::operator()(const Post* a, const Post* b) const
{
    if(a->pinned()!=b->pinned())
    {
        return a->pinned();
    }
    if(sort_==FeedSort::MostLiked && a->likeCount()!=b->likeCount())
    {
        return a->likeCount()>b->likeCount();
    }
    return *b<*a;
}
