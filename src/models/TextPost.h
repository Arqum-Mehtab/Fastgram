#pragma once
#include "Post.h"

class TextPost final : public Post {
public:
    PostType type() const override;
    const char* kind() const override;
};

