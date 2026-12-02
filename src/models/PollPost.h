#pragma once
#include "Post.h"

struct PollVote
{
    Id user=0;
    unsigned char option=0;
};

class PollPost final : public Post
{
public:
    PostType type() const override
    {
        return PostType::Poll;
    }
    const char* kind() const override
    {
        return "Poll";
    }
    const DynamicArray<std::string>& options() const override
    {
        return options_;
    }
    int votes(int option) const override;
    bool voted(Id user) const override;
    void vote(Id user, int option) override;
    void removeVoter(Id user) override;
protected:
    void setContent(const PostDraft& data) override;
    void writeContent(Writer& out) const override;
    void readContent(Reader& in) override;
private:
    DynamicArray<std::string> options_;
    DynamicArray<PollVote> votes_;
};
