#pragma once
#include "FeedOrder.h"
#include "DeletePostAction.h"
#include "UserManager.h"
#include "models/Comment.h"
#include <functional>

namespace ftg {
class FileManager;
class PostManager {
public:
    PostManager(UserManager& users, EventBus& events, Id& nextPost, Id& nextComment);
    void groupAccess(std::function<bool(Id, Id)> canView, std::function<bool(Id, Id)> canModerate);
    Id create(Id author, const PostDraft& draft, Time time = Time::now());
    const Post* get(Id id) const;
    const Post& requireVisible(Id viewer, Id id) const;
    bool visible(Id viewer, const Post& post) const;
    std::vector<const Post*> home(Id viewer, FeedSort sort) const;
    std::vector<const Post*> explore(Id viewer) const;
    std::vector<const Post*> profile(Id viewer, Id author) const;
    std::vector<const Post*> groupFeed(Id viewer, Id group) const;
    std::vector<const Post*> campus(Id viewer, bool notices) const;
    std::vector<const Post*> tagged(Id viewer, std::string_view tag) const;
    const auto& tags() const { return tags_; }
    const auto& all() const { return posts_; }
    void edit(Id actor, Id id, std::string_view caption);
    bool mayDelete(Id actor, const Post& post) const;
    void erase(Id actor, Id id, double now);
    void undo(Id actor, Id id, double now);
    std::vector<Id> expire(double now);
    std::vector<Id> eraseAccount(Id account);
    std::vector<Id> eraseGroup(Id group);
    bool pending(Id post) const { return deleted_.count(post) != 0; }
    void like(Id actor, Id post, bool state);
    void vote(Id actor, Id post, std::size_t option);
    void claim(Id actor, Id post);
    Id addComment(Id actor, Id post, Id parent, std::string_view text);
    const Comment* comment(Id id) const;
    std::vector<const Comment*> replies(Id viewer, Id post, Id parent) const;
    std::size_t commentCount(Id viewer, Id post) const;
    void deleteComment(Id actor, Id comment);
    void likeComment(Id actor, Id comment, bool state);
    void loadPosts(const FileManager& files);
    void loadComments(const FileManager& files);
    void validateTags(const FileManager& files) const;
    void save(const FileManager& files) const;
private:
    void rebuildTags();
    void eraseNow(Id post);
    bool commentVisible(Id viewer, const Comment& comment, const Post& post) const;
    std::vector<const Post*> matching(Id viewer, const std::function<bool(const Post&)>& accept,
                                     FeedSort order = FeedSort::Newest) const;
    UserManager& users_;
    EventBus& events_;
    Id& nextPost_;
    Id& nextComment_;
    std::map<Id, std::unique_ptr<Post>> posts_;
    std::map<Id, Comment> comments_;
    std::map<Id, DeletePostAction> deleted_;
    std::map<std::string, std::set<Id>> tags_;
    std::function<bool(Id, Id)> groupView_, groupModerate_;
};
}
