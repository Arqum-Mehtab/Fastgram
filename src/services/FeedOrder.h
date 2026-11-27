#pragma once
#include "models/Post.h"
namespace ftg {
enum class FeedSort { Newest, MostLiked, Following };
class FeedOrder {
public:
    explicit FeedOrder(FeedSort sort) : sort_(sort) {}
    bool operator()(const Post* a, const Post* b) const;
private:
    FeedSort sort_;
};
}
