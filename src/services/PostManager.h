#pragma once
#include "FeedOrder.h"
#include "DeletePostAction.h"
#include "UserManager.h"
#include "core/DynamicArray.h"
#include "models/Comment.h"
#include <string>

class FileManager;

struct DeletedPostEntry
{
    Id id=0;
    DeletePostAction action=DeletePostAction(0, 0.0);
};

struct TagEntry
{
    std::string tag="";
    DynamicArray<Id> posts;
};

class PostManager
{
public:
    typedef bool (*GroupAccessFn)(Id user, Id group, void* context);

    PostManager(UserManager& users, EventBus& events, Id& nextPost, Id& nextComment);
    ~PostManager();
    PostManager(const PostManager&)=delete;
    PostManager& operator=(const PostManager&)=delete;
    void groupAccess(GroupAccessFn canView, GroupAccessFn canModerate, void* context);
    Id create(Id author, const PostDraft& draft, Time time=Time::now());
    const Post* get(Id id) const;
    const Post& requireVisible(Id viewer, Id id) const;
    bool visible(Id viewer, const Post& post) const;
    DynamicArray<const Post*> home(Id viewer, FeedSort sort) const;
    DynamicArray<const Post*> explore(Id viewer) const;
    DynamicArray<const Post*> profile(Id viewer, Id author) const;
    DynamicArray<const Post*> groupFeed(Id viewer, Id group) const;
    DynamicArray<const Post*> campus(Id viewer, bool notices) const;
    DynamicArray<const Post*> tagged(Id viewer, const std::string& tag) const;
    const DynamicArray<TagEntry>& tags() const
    {
        return tags_;
    }
    const DynamicArray<Post*>& all() const
    {
        return posts_;
    }
    void edit(Id actor, Id id, const std::string& caption);
    bool mayDelete(Id actor, const Post& post) const;
    void erase(Id actor, Id id, double now);
    void undo(Id actor, Id id, double now);
    DynamicArray<Id> expire(double now);
    DynamicArray<Id> eraseAccount(Id account);
    DynamicArray<Id> eraseGroup(Id group);
    bool pending(Id post) const;
    void like(Id actor, Id post, bool state);
    void vote(Id actor, Id post, int option);
    void claim(Id actor, Id post);
    Id addComment(Id actor, Id post, Id parent, const std::string& text);
    const Comment* comment(Id id) const;
    DynamicArray<const Comment*> replies(Id viewer, Id post, Id parent) const;
    int commentCount(Id viewer, Id post) const;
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
    int findPostIndex(Id id) const;
    int findCommentIndex(Id id) const;
    int findDeletedIndex(Id id) const;
    void sortPosts(DynamicArray<const Post*>& results, FeedSort order) const;
    UserManager& users_;
    EventBus& events_;
    Id& nextPost_;
    Id& nextComment_;
    DynamicArray<Post*> posts_;
    DynamicArray<Comment> comments_;
    DynamicArray<DeletedPostEntry> deleted_;
    DynamicArray<TagEntry> tags_;
    GroupAccessFn groupView_=nullptr;
    GroupAccessFn groupModerate_=nullptr;
    void* groupContext_=nullptr;
};
