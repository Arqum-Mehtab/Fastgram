#pragma once
#include "Likeable.h"
#include "core/Time.h"
#include <string>

class Comment final : public Serializable, public Likeable
{
public:
    Comment()=default;
    Comment(Id id, Id post, Id author, Id parent, const std::string& text, Time time=Time::now());
    unsigned char tag() const override
    {
        return 1;
    }
    Id id() const override
    {
        return id_;
    }
    Id post() const
    {
        return post_;
    }
    Id author() const
    {
        return author_;
    }
    Id parent() const
    {
        return parent_;
    }
    void reparent(Id id)
    {
        parent_=id;
    }
    Time time() const
    {
        return time_;
    }
    const std::string& text() const
    {
        return text_;
    }
    void write(Writer& out) const override;
    void read(Reader& in) override;
private:
    Id id_=0;
    Id post_=0;
    Id author_=0;
    Id parent_=0;
    std::string text_;
    Time time_;
};
