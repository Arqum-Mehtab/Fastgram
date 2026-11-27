#include "SearchEngine.h"
#include "core/RollNumber.h"
#include <algorithm>
namespace ftg {
std::vector<const Account*> SearchEngine::people(Id viewer, std::string_view term, const std::vector<Id>* scope) const {
    if (!term.empty() && term.front() == '@') term.remove_prefix(1);
    const auto query = lower(term);
    std::vector<const Account*> matches;
    for (const auto& item : users_.all()) {
        const auto& account = *item.second;
        if ((!scope || std::find(scope->begin(), scope->end(), account.id()) != scope->end()) &&
            users_.visible(viewer, account.id(), false) &&
            (lower(account.display()).find(query) != std::string::npos || account.username().find(query) != std::string::npos))
            matches.push_back(&account);
    }
    std::sort(matches.begin(), matches.end(), [](const auto* a, const auto* b) { return a->username() < b->username(); });
    return matches;
}
std::vector<const Post*> SearchEngine::captions(Id viewer, std::string_view term) const {
    if (!term.empty() && term.front() == '#') return posts_.tagged(viewer, term.substr(1));
    const auto query = lower(term);
    std::vector<const Post*> matches;
    for (const auto& item : posts_.all()) {
        const auto& post = *item.second;
        if (!post.group() && posts_.visible(viewer, post) &&
            (lower(post.caption()).find(query) != std::string::npos || lower(post.title()).find(query) != std::string::npos))
            matches.push_back(&post);
    }
    std::sort(matches.begin(), matches.end(), FeedOrder(FeedSort::Newest));
    return matches;
}
std::vector<std::string> SearchEngine::tags(Id viewer, std::string_view term) const {
    if (!term.empty() && term.front() == '#') term.remove_prefix(1);
    const auto query = lower(term);
    std::vector<std::string> matches;
    for (const auto& item : posts_.tags()) {
        if (item.first.find(query) != std::string::npos && !posts_.tagged(viewer, item.first).empty()) matches.push_back(item.first);
    }
    return matches;
}
}
