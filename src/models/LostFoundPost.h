#pragma once
#include "Post.h"

class LostFoundPost final : public Post
{
public:
    PostType type() const override
    {
        return PostType::LostFound;
    }
    const char* kind() const override
    {
        return found_ ? "Found item" : "Lost item";
    }
    std::string title() const override
    {
        return title_;
    }
    std::string state() const override
    {
        return (claimed_ ? "Claimed" : "Open")+std::string(" / ")+place_;
    }
    bool canClaim(Id actor) const override
    {
        return !claimed_ && actor==author();
    }
    void claim(Id actor) override;
protected:
    bool needsCaption() const override
    {
        return false;
    }
    void setContent(const PostDraft& data) override;
    void writeContent(Writer& out) const override;
    void readContent(Reader& in) override;
private:
    std::string title_;
    std::string place_;
    bool found_=false;
    bool claimed_=false;
};
