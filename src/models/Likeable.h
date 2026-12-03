#pragma once
#include "core/DynamicArray.h"
#include "core/Serializable.h"

class Likeable
{
public:
    bool liked(Id user) const
    {
        return likes_.contains(user);
    }
    int likeCount() const
    {
        return likes_.size();
    }
    bool setLike(Id user, bool liked);
    void writeLikes(Writer& out) const;
    void readLikes(Reader& in);
    const DynamicArray<Id>& likes() const
    {
        return likes_;
    }
private:
    DynamicArray<Id> likes_;
};
