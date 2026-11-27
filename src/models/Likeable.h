#pragma once
#include "core/Serializable.h"
#include <set>

namespace ftg {
class Likeable {
public:
    bool liked(Id user) const { return likes_.count(user) != 0; }
    std::size_t likeCount() const { return likes_.size(); }
    bool setLike(Id user, bool liked);
    void writeLikes(Writer& out) const;
    void readLikes(Reader& in);
    const std::set<Id>& likes() const { return likes_; }
private:
    std::set<Id> likes_;
};
}
