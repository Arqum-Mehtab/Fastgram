#include "Likeable.h"
#include "core/Error.h"
#include "core/Reader.h"
#include "core/Writer.h"

bool Likeable::setLike(Id user, bool liked)
{
    if(user==0)
    {
        throw RuleError("Sign in to like content.");
    }
    if(liked)
    {
        if(likes_.contains(user))
        {
            return false;
        }
        likes_.push_back(user);
        return true;
    }
    int index=likes_.findIndex(user);
    if(index==-1)
    {
        return false;
    }
    likes_.eraseAt(index);
    return true;
}

void Likeable::writeLikes(Writer& out) const
{
    out.number(static_cast<unsigned int>(likes_.size()));
    for(int i=0;i<likes_.size();i++)
    {
        out.number(likes_[i]);
    }
}

void Likeable::readLikes(Reader& in)
{
    unsigned int count=in.count(200000);
    likes_.clear();
    for(unsigned int i=0;i<count;i++)
    {
        Id user=in.number();
        if(user==0 || likes_.contains(user))
        {
            throw DataError("Invalid like ID");
        }
        likes_.push_back(user);
    }
}
