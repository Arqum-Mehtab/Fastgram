#pragma once
#include "Post.h"
#include <memory>
namespace ftg {
class PostFactory {
public:
    static std::unique_ptr<Post> make(PostType type);
};
}
