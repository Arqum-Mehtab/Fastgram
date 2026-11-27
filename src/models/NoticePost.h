#pragma once
#include "Post.h"
namespace ftg {
class NoticePost final : public Post {
public:
    PostType type() const override;
    const char* kind() const override;
    bool pinned() const override;
};
}
