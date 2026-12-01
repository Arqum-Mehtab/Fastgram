#pragma once

#include "DeletePostAction.h"
#include "UserManager.h"
#include "models/Comment.h"
#include "models/Post.h"
#include <cstddef>
#include <string>
#include <string_view>

using namespace std;
enum FeedSort
{
    Newest = 1,
    Oldest,
    Popular
};

struct PostEntry
{
    Id postId = 0;
    Post* post = nullptr;
};

struct CommentEntry
{
    Id commentId = 0;
    Comment comment;
};

struct DeletedPostEntry
{
    Id postId = 0;
    DeletePostAction action;
};

struct TagEntry
{
    string tagName;
    Id* postIds = nullptr;
    size_t postCount = 0;
};

class PostManager
{
public:
    using GroupAccessCheck = bool (*)(Id, Id);
    using PostPredicate = bool (*)(const Post&);
    PostManager(UserManager& users, EventBus& events, Id& nextPost, Id& nextComment);
    ~PostManager();
    PostManager(const PostManager& otherManager);
    PostManager& operator=(const PostManager& otherManager);
    void groupAccess(GroupAccessCheck canView, GroupAccessCheck canModerate);
    Id create(Id author, const PostDraft& draft, Time time = Time::now());
    const Post* get(Id id) const;
    const Post& requireVisible(Id viewer, Id id) const;
    bool visible(Id viewer, const Post& post) const;
    const Post** home(Id viewer, FeedSort sort, size_t& count) const;
    const Post** explore(Id viewer, size_t& count) const;
    const Post** profile(Id viewer, Id author, size_t& count) const;
    const Post** groupFeed(Id viewer, Id group, size_t& count) const;
    const Post** campus(Id viewer, bool notices, size_t& count) const;
    const Post** tagged(Id viewer, string_view tag, size_t& count) const;
    const TagEntry* tags(size_t& count) const
    {
        count = tagCount;
        return tagEntries;
    }
    const PostEntry* all(size_t& count) const
    {
        count = postCount;
        return postEntries;
    }
    void edit(Id actor, Id id, string_view caption);
    bool mayDelete(Id actor, const Post& post) const;
    void erase(Id actor, Id id, double now);
    void undo(Id actor, Id id, double now);
    Id* expire(double now, size_t& count);
    Id* eraseAccount(Id account, size_t& count);
    Id* eraseGroup(Id group, size_t& count);
    bool pending(Id post) const;
    void like(Id actor, Id post, bool state);
    void vote(Id actor, Id post, size_t option);
    void claim(Id actor, Id post);
    Id addComment(Id actor, Id post, Id parent, string_view text);
    const Comment* comment(Id id) const;
    const Comment** replies(Id viewer, Id post, Id parent, size_t& count) const;
    size_t commentCount(Id viewer, Id post) const;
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
    const Post** matching(Id viewer, PostPredicate accept, FeedSort order, size_t& count) const;
    void clearEntries();

    UserManager& users;
    EventBus& events;
    Id& nextPostId;
    Id& nextCommentId;

    PostEntry* postEntries = nullptr;
    size_t postCount = 0;

    CommentEntry* commentEntries = nullptr;
    size_t commentCountStored = 0;

    DeletedPostEntry* deletedEntries = nullptr;
    size_t deletedCount = 0;

    TagEntry* tagEntries = nullptr;
    size_t tagCount = 0;

    GroupAccessCheck groupView = nullptr;
    GroupAccessCheck groupModerate = nullptr;
};