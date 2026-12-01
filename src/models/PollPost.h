#pragma once
#include "Post.h"
#include <cstddef>
#include <cstdint>
#include <string>

using namespace std;

struct PollVote {
    Id userId = 0;
    uint8_t optionIndex = 0;
};

class PollPost final : public Post {
public:
    PollPost() = default;
    ~PollPost() override;
    PollPost(const PollPost& other);
    PollPost& operator=(const PollPost& other);

    PostType type() const override { return PostType::POST_POLL; }
    const char* kind() const override { return "Poll"; }
    const string* options(size_t& count) const override {
        count = optionCount_;
        return options_;
    }
    size_t votes(size_t option) const override;
    bool voted(Id user) const override;
    void vote(Id user, size_t option) override;
    void removeVoter(Id user) override;

protected:
    void setContent(const PostDraft& data) override;
    void writeContent(Writer& out) const override;
    void readContent(Reader& in) override;

private:
    string* options_ = nullptr;
    size_t optionCount_ = 0;

    PollVote* votes_ = nullptr;
    size_t voteCount_ = 0;
};