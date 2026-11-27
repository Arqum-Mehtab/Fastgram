#include "PollPost.h"
#include "core/Error.h"
#include "core/Reader.h"
#include "core/TextParser.h"
#include "core/Writer.h"
#include <algorithm>
#include <set>

namespace ftg {
void PollPost::setContent(const PostDraft& data) {
    if (data.options.size() < 2 || data.options.size() > 4) throw RuleError("Enter two to four poll options.");
    std::set<std::string> seen;
    for (const auto& option : data.options) {
        if (textLength(option) > 64 || option.find_first_not_of(" \t\r\n") == std::string::npos ||
            !seen.insert(option).second) throw RuleError("Poll options must be distinct and 1-64 characters.");
    }
    options_ = data.options;
}
std::size_t PollPost::votes(std::size_t option) const {
    return static_cast<std::size_t>(std::count_if(votes_.begin(), votes_.end(),
        [option](const auto& vote) { return vote.second == option; }));
}
void PollPost::vote(Id user, std::size_t option) {
    if (!user || option >= options_.size()) throw RuleError("Select a valid poll option.");
    if (!votes_.emplace(user, static_cast<std::uint8_t>(option)).second) throw RuleError("You already voted.");
}
void PollPost::writeContent(Writer& out) const {
    out.number(static_cast<std::uint32_t>(options_.size()));
    for (const auto& value : options_) out.text(value);
    out.number(static_cast<std::uint32_t>(votes_.size()));
    for (const auto& item : votes_) { out.number(item.first); out.byte(item.second); }
}
void PollPost::readContent(Reader& in) {
    PostDraft data;
    const auto numOptions = in.count(4);
    for (std::uint32_t i = 0; i < numOptions; ++i) data.options.push_back(in.text(64 * 4));
    setContent(data);
    const auto numVotes = in.count(200000);
    for (std::uint32_t i = 0; i < numVotes; ++i) {
        const auto user = in.number();
        vote(user, in.byte());
    }
}
}
