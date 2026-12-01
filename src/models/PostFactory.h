#pragma once
#pragma once
#include "Post.h"

class PostFactory {
public:
    static Post* make(PostType type);
};
