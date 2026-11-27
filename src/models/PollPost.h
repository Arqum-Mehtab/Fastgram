#pragma once
#include "Post.h"
#include <map>

namespace ftg {
class PollPost final : public Post {
public:
    PostType type() const override { return PostType::Poll; }
    const char* kind() const override { return "Poll"; }
    const std::vector<std::string>& options() const override { return options_; }
    std::size_t votes(std::size_t option) const override;
    bool voted(Id user) const override { return votes_.count(user) != 0; }
    void vote(Id user, std::size_t option) override;
    void removeVoter(Id user) override { votes_.erase(user); }
protected:
    void setContent(const PostDraft& data) override;
    void writeContent(Writer& out) const override;
    void readContent(Reader& in) override;
private:
    std::vector<std::string> options_;
    std::map<Id, std::uint8_t> votes_;
};
}
