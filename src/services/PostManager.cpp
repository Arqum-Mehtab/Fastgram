#include "PostManager.h"
#include "FileManager.h"
#include "core/Error.h"
#include "core/RollNumber.h"
#include "core/TextParser.h"
#include "models/PostFactory.h"
#include <algorithm>
#include <sstream>

namespace ftg {
PostManager::PostManager(UserManager& users, EventBus& events, Id& nextPost, Id& nextComment)
    : users_(users), events_(events), nextPost_(nextPost), nextComment_(nextComment) {}
void PostManager::groupAccess(std::function<bool(Id, Id)> canView, std::function<bool(Id, Id)> canModerate) {
    groupView_ = std::move(canView);
    groupModerate_ = std::move(canModerate);
}
Id PostManager::create(Id author, const PostDraft& draft, Time time) {
    const auto& owner = users_.require(author);
    if (nextPost_ == UINT32_MAX) throw RuleError("No post IDs remain.");
    auto post = PostFactory::make(draft.type);
    if (post->pinned() && (!owner.canNotice() || draft.group)) throw RuleError("Only Faculty, Society and Admin accounts can publish campus notices.");
    if (draft.group && (!groupView_ || !groupView_(author, draft.group))) throw RuleError("You are not a member of this study group.");
    post->initialize(nextPost_, author, draft, time);
    const auto id = nextPost_++;
    const bool notice = post->pinned();
    posts_.emplace(id, std::move(post));
    rebuildTags();
    events_.publish({notice ? EventKind::Notice : EventKind::Activity, author, 0, id, 0, "post.created"});
    return id;
}
const Post* PostManager::get(Id id) const {
    const auto found = posts_.find(id);
    return found == posts_.end() || pending(id) ? nullptr : found->second.get();
}
const Post& PostManager::requireVisible(Id viewer, Id id) const {
    const auto* post = get(id);
    if (!post || !visible(viewer, *post)) throw RuleError("This post is unavailable.");
    return *post;
}
bool PostManager::visible(Id viewer, const Post& post) const {
    if (pending(post.id()) || users_.has(viewer, post.author(), Relation::Mute)) return false;
    if (post.group()) return users_.visible(viewer, post.author(), false) && groupView_ && groupView_(viewer, post.group());
    return users_.visible(viewer, post.author(), true);
}
std::vector<const Post*> PostManager::matching(Id viewer, const std::function<bool(const Post&)>& accept, FeedSort order) const {
    std::vector<const Post*> results;
    for (const auto& item : posts_) if (visible(viewer, *item.second) && accept(*item.second)) results.push_back(item.second.get());
    std::sort(results.begin(), results.end(), FeedOrder(order));
    return results;
}
std::vector<const Post*> PostManager::home(Id viewer, FeedSort sort) const {
    return matching(viewer, [&](const Post& post) {
        return !post.group() && (post.pinned() || (post.author() == viewer && sort != FeedSort::Following) ||
            users_.has(viewer, post.author(), Relation::Follow));
    }, sort);
}
std::vector<const Post*> PostManager::explore(Id viewer) const {
    return matching(viewer, [&](const Post& post) { return !post.group() && !users_.require(post.author()).isPrivate(); });
}
std::vector<const Post*> PostManager::profile(Id viewer, Id author) const {
    return matching(viewer, [=](const Post& post) { return !post.group() && post.author() == author; });
}
std::vector<const Post*> PostManager::groupFeed(Id viewer, Id group) const {
    return matching(viewer, [=](const Post& post) { return post.group() == group; });
}
std::vector<const Post*> PostManager::campus(Id viewer, bool notices) const {
    return matching(viewer, [=](const Post& post) {
        return !post.group() && (notices ? post.pinned() : post.type() == PostType::LostFound);
    });
}
std::vector<const Post*> PostManager::tagged(Id viewer, std::string_view tag) const {
    const auto found = tags_.find(lower(tag));
    if (found == tags_.end()) return {};
    return matching(viewer, [&](const Post& post) { return !post.group() && found->second.count(post.id()) != 0; });
}
void PostManager::edit(Id actor, Id id, std::string_view caption) {
    const auto& post = requireVisible(actor, id);
    if (post.author() != actor) throw RuleError("Only the author can edit this post.");
    posts_.at(id)->edit(caption);
    rebuildTags();
    events_.publish({EventKind::Activity, actor, 0, id, 0, "post.edited"});
}
bool PostManager::mayDelete(Id actor, const Post& post) const {
    return users_.require(actor).canDeletePost(post.author()) ||
        (post.group() && groupModerate_ && groupModerate_(actor, post.group()));
}
void PostManager::erase(Id actor, Id id, double now) {
    const auto& post = requireVisible(actor, id);
    if (!mayDelete(actor, post)) throw RuleError("You cannot delete this post.");
    deleted_.emplace(id, DeletePostAction(actor, now));
    rebuildTags();
    events_.publish({EventKind::Activity, actor, 0, id, 0, "post.deleted"});
}
void PostManager::undo(Id actor, Id id, double now) {
    const auto found = deleted_.find(id);
    if (found == deleted_.end() || !found->second.canUndo(actor, now)) throw RuleError("The undo period has ended.");
    deleted_.erase(found);
    rebuildTags();
    events_.publish({EventKind::Activity, actor, 0, id, 0, "post.restored"});
}
void PostManager::eraseNow(Id post) {
    for (auto it = comments_.begin(); it != comments_.end();) {
        if (it->second.post() == post) it = comments_.erase(it); else ++it;
    }
    posts_.erase(post);
    deleted_.erase(post);
}
std::vector<Id> PostManager::expire(double now) {
    std::vector<Id> expired;
    for (const auto& entry : deleted_) if (entry.second.expired(now)) expired.push_back(entry.first);
    for (auto post : expired) eraseNow(post);
    return expired;
}
std::vector<Id> PostManager::eraseAccount(Id account) {
    std::vector<Id> removed;
    for (auto& item : posts_) {
        if (item.second->author() == account) removed.push_back(item.first);
        else { item.second->setLike(account, false); item.second->removeVoter(account); }
    }
    for (const auto id : removed) eraseNow(id);
    for (auto it = comments_.begin(); it != comments_.end();) {
        if (it->second.author() == account) {
            const auto id = it->first, parent = it->second.parent();
            for (auto& other : comments_) if (other.second.parent() == id) other.second.reparent(parent);
            it = comments_.erase(it);
        } else { it->second.setLike(account, false); ++it; }
    }
    rebuildTags();
    return removed;
}
std::vector<Id> PostManager::eraseGroup(Id group) {
    std::vector<Id> removed;
    for (const auto& item : posts_) if (item.second->group() == group) removed.push_back(item.first);
    for (const auto id : removed) eraseNow(id);
    rebuildTags();
    return removed;
}
void PostManager::like(Id actor, Id post, bool state) {
    const auto& value = requireVisible(actor, post);
    if (!posts_.at(post)->setLike(actor, state)) return;
    events_.publish({state ? EventKind::Like : EventKind::Activity, actor, value.author(), post, 0, state ? "post.liked" : "post.unliked"});
}
void PostManager::vote(Id actor, Id post, std::size_t option) {
    requireVisible(actor, post);
    users_.require(actor);
    posts_.at(post)->vote(actor, option);
    events_.publish({EventKind::Activity, actor, 0, post, 0, "post.voted"});
}
void PostManager::claim(Id actor, Id post) {
    requireVisible(actor, post);
    posts_.at(post)->claim(actor);
    events_.publish({EventKind::Activity, actor, 0, post, 0, "item.claimed"});
}
Id PostManager::addComment(Id actor, Id post, Id parent, std::string_view text) {
    const auto& value = requireVisible(actor, post);
    if (nextComment_ == UINT32_MAX) throw RuleError("No comment IDs remain.");
    const auto* replyTo = comment(parent);
    if (parent && (!replyTo || replyTo->post() != post || !commentVisible(actor, *replyTo, value)))
        throw RuleError("That reply destination is unavailable.");
    auto root = replyTo;
    unsigned depth = 0;
    while (root && ++depth < 64) root = comment(root->parent());
    if (depth >= 64) throw RuleError("The reply thread has reached 64 levels.");
    const auto id = nextComment_;
    comments_.emplace(id, Comment(id, post, actor, parent, text));
    ++nextComment_;
    const bool restricted = users_.has(value.author(), actor, Relation::Restrict);
    const auto receiver = restricted || !replyTo ? value.author() : replyTo->author();
    events_.publish({parent ? EventKind::Reply : EventKind::Comment, actor, receiver, post, id, parent ? "comment.replied" : "comment.created"});
    return id;
}
const Comment* PostManager::comment(Id id) const {
    const auto found = comments_.find(id);
    return found == comments_.end() ? nullptr : &found->second;
}
bool PostManager::commentVisible(Id viewer, const Comment& c, const Post& post) const {
    for (auto* cursor = &c; cursor; cursor = comment(cursor->parent()))
        if (!users_.commentVisible(viewer, cursor->author(), post.author())) return false;
    return true;
}
std::vector<const Comment*> PostManager::replies(Id viewer, Id post, Id parent) const {
    const auto& owner = requireVisible(viewer, post);
    std::vector<const Comment*> results;
    for (const auto& item : comments_) {
        const auto& c = item.second;
        if (c.post() == post && c.parent() == parent && commentVisible(viewer, c, owner)) results.push_back(&c);
    }
    return results;
}
std::size_t PostManager::commentCount(Id viewer, Id post) const {
    const auto& owner = requireVisible(viewer, post);
    return static_cast<std::size_t>(std::count_if(comments_.begin(), comments_.end(), [&](const auto& item) {
        return item.second.post() == post && commentVisible(viewer, item.second, owner);
    }));
}
void PostManager::deleteComment(Id actor, Id id) {
    const auto* c = comment(id);
    if (!c || c->author() != actor) throw RuleError("You can delete your own comments.");
    requireVisible(actor, c->post());
    const auto post = c->post(), parent = c->parent();
    for (auto& item : comments_) if (item.second.parent() == id) item.second.reparent(parent);
    comments_.erase(id);
    events_.publish({EventKind::Activity, actor, 0, post, id, "comment.deleted"});
}
void PostManager::likeComment(Id actor, Id id, bool state) {
    const auto* c = comment(id);
    if (!c || !commentVisible(actor, *c, requireVisible(actor, c->post()))) throw RuleError("This comment is unavailable.");
    if (!comments_.at(id).setLike(actor, state)) return;
    events_.publish({state ? EventKind::Like : EventKind::Activity, actor, c->author(), c->post(), id,
        state ? "comment.liked" : "comment.unliked"});
}
void PostManager::rebuildTags() {
    tags_.clear();
    for (const auto& item : posts_) {
        if (pending(item.first) || item.second->group()) continue;
        for (const auto& link : TextParser::links(item.second->caption())) if (link.prefix == '#') tags_[link.token].insert(item.first);
    }
}
void PostManager::loadPosts(const FileManager& files) {
    decltype(posts_) loaded;
    auto next = nextPost_;
    files.readRecords("posts.dat", [&](std::uint8_t tag, Reader& in) {
        auto post = PostFactory::make(static_cast<PostType>(tag));
        post->read(in);
        const auto id = post->id();
        if (id == UINT32_MAX) throw DataError("Invalid post ID");
        next = std::max(next, id + 1);
        if (users_.get(post->author()) && !loaded.emplace(id, std::move(post)).second)
            throw DataError("Duplicate post ID");
    });
    posts_ = std::move(loaded);
    nextPost_ = next;
    rebuildTags();
}
void PostManager::loadComments(const FileManager& files) {
    decltype(comments_) loaded;
    auto next = nextComment_;
    files.readRecords("comments.dat", [&](std::uint8_t tag, Reader& in) {
        if (tag != 1) throw DataError("Unknown comment tag");
        Comment comment;
        comment.read(in);
        const auto id = comment.id();
        if (id == UINT32_MAX) throw DataError("Invalid comment ID");
        next = std::max(next, id + 1);
        if (get(comment.post()) && users_.get(comment.author()) && !loaded.emplace(id, std::move(comment)).second)
            throw DataError("Duplicate comment ID");
    });
    for (auto& item : loaded) {
        const auto parent = loaded.find(item.second.parent());
        if (parent == loaded.end() || parent->second.post() != item.second.post()) item.second.reparent(0);
    }
    comments_ = std::move(loaded);
    nextComment_ = next;
}
namespace {
std::string renderTags(const std::map<std::string, std::set<Id>>& tags) {
    std::ostringstream output;
    for (const auto& entry : tags) {
        output << '#' << entry.first;
        for (const auto id : entry.second) output << ' ' << id;
        output << '\n';
    }
    return output.str();
}
}
void PostManager::validateTags(const FileManager& files) const {
    if (files.readText("tags.txt") != renderTags(tags_)) throw DataError("tags.txt does not match posts and was rebuilt.");
}
void PostManager::save(const FileManager& files) const {
    std::vector<const Serializable*> records;
    for (const auto& item : posts_) if (!pending(item.first)) records.push_back(item.second.get());
    files.writeRecords("posts.dat", records);
    records.clear();
    for (const auto& item : comments_) if (!pending(item.second.post())) records.push_back(&item.second);
    files.writeRecords("comments.dat", records);
    files.text("tags.txt", renderTags(tags_));
}
}
