#include "PostManager.h"
#include "FileManager.h"
#include "core/Error.h"
#include "core/RollNumber.h"
#include "core/TextParser.h"
#include "models/PostFactory.h"

struct PostLoadState
{
    const UserManager* users=nullptr;
    DynamicArray<Post*> posts;
    Id next=1;
};

struct CommentLoadState
{
    const DynamicArray<Post*>* posts=nullptr;
    const UserManager* users=nullptr;
    DynamicArray<Comment> comments;
    Id next=1;
};

static void deletePosts(DynamicArray<Post*>& list)
{
    for(int i=0;i<list.size();i++)
    {
        delete list[i];
    }
    list.clear();
}

static void decodePostRecord(unsigned char tag, Reader& in, void* context)
{
    PostLoadState* state=static_cast<PostLoadState*>(context);
    Post* post=PostFactory::make(static_cast<PostType>(tag));
    try
    {
        post->read(in);
        Id id=post->id();
        if(id==0xffffffffu)
        {
            throw DataError("Invalid post ID");
        }
        if(id+1>state->next)
        {
            state->next=id+1;
        }
        if(state->users->get(post->author())!=nullptr)
        {
            for(int i=0;i<state->posts.size();i++)
            {
                if(state->posts[i]->id()==id)
                {
                    throw DataError("Duplicate post ID");
                }
            }
            state->posts.push_back(post);
        }
        else
        {
            delete post;
        }
    }
    catch(...)
    {
        delete post;
        throw;
    }
}

static void decodeCommentRecord(unsigned char tag, Reader& in, void* context)
{
    CommentLoadState* state=static_cast<CommentLoadState*>(context);
    if(tag!=1)
    {
        throw DataError("Unknown comment tag");
    }
    Comment comment;
    comment.read(in);
    Id id=comment.id();
    if(id==0xffffffffu)
    {
        throw DataError("Invalid comment ID");
    }
    if(id+1>state->next)
    {
        state->next=id+1;
    }
    bool postExists=false;
    for(int i=0;i<state->posts->size();i++)
    {
        if((*state->posts)[i]->id()==comment.post())
        {
            postExists=true;
            break;
        }
    }
    if(postExists && state->users->get(comment.author())!=nullptr)
    {
        for(int i=0;i<state->comments.size();i++)
        {
            if(state->comments[i].id()==id)
            {
                throw DataError("Duplicate comment ID");
            }
        }
        state->comments.push_back(comment);
    }
}

static std::string renderTags(const DynamicArray<TagEntry>& tags)
{
    std::string output="";
    for(int i=0;i<tags.size();i++)
    {
        output+="#"+tags[i].tag;
        for(int j=0;j<tags[i].posts.size();j++)
        {
            output+=" "+std::to_string(tags[i].posts[j]);
        }
        output+="\n";
    }
    return output;
}

PostManager::PostManager(UserManager& users, EventBus& events, Id& nextPost, Id& nextComment)
    : users_(users), events_(events), nextPost_(nextPost), nextComment_(nextComment)
{
}

PostManager::~PostManager()
{
    deletePosts(posts_);
}

void PostManager::groupAccess(GroupAccessFn canView, GroupAccessFn canModerate, void* context)
{
    groupView_=canView;
    groupModerate_=canModerate;
    groupContext_=context;
}

int PostManager::findPostIndex(Id id) const
{
    for(int i=0;i<posts_.size();i++)
    {
        if(posts_[i]->id()==id)
        {
            return i;
        }
    }
    return -1;
}

int PostManager::findCommentIndex(Id id) const
{
    for(int i=0;i<comments_.size();i++)
    {
        if(comments_[i].id()==id)
        {
            return i;
        }
    }
    return -1;
}

int PostManager::findDeletedIndex(Id id) const
{
    for(int i=0;i<deleted_.size();i++)
    {
        if(deleted_[i].id==id)
        {
            return i;
        }
    }
    return -1;
}

bool PostManager::pending(Id post) const
{
    return findDeletedIndex(post)!=-1;
}

void PostManager::sortPosts(DynamicArray<const Post*>& results, FeedSort order) const
{
    FeedOrder cmp(order);
    for(int i=0;i<results.size();i++)
    {
        for(int j=i+1;j<results.size();j++)
        {
            if(cmp(results[j], results[i]))
            {
                const Post* tmp=results[i];
                results[i]=results[j];
                results[j]=tmp;
            }
        }
    }
}

Id PostManager::create(Id author, const PostDraft& draft, Time time)
{
    const Account& owner=users_.require(author);
    if(nextPost_==0xffffffffu)
    {
        throw RuleError("No post IDs remain.");
    }
    Post* post=PostFactory::make(draft.type);
    try
    {
        if(post->pinned() && (!owner.canNotice() || draft.group!=0))
        {
            throw RuleError("Only Faculty, Society and Admin accounts can publish campus notices.");
        }
        if(draft.group!=0 && (groupView_==nullptr || !groupView_(author, draft.group, groupContext_)))
        {
            throw RuleError("You are not a member of this study group.");
        }
        post->initialize(nextPost_, author, draft, time);
    }
    catch(...)
    {
        delete post;
        throw;
    }
    Id id=nextPost_;
    nextPost_++;
    bool notice=post->pinned();
    posts_.push_back(post);
    rebuildTags();
    Event ev;
    ev.kind=notice ? EventKind::Notice : EventKind::Activity;
    ev.actor=author;
    ev.post=id;
    ev.action="post.created";
    events_.publish(ev);
    return id;
}

const Post* PostManager::get(Id id) const
{
    if(pending(id))
    {
        return nullptr;
    }
    int idx=findPostIndex(id);
    return idx==-1 ? nullptr : posts_[idx];
}

const Post& PostManager::requireVisible(Id viewer, Id id) const
{
    const Post* post=get(id);
    if(post==nullptr || !visible(viewer, *post))
    {
        throw RuleError("This post is unavailable.");
    }
    return *post;
}

bool PostManager::visible(Id viewer, const Post& post) const
{
    if(pending(post.id()) || users_.has(viewer, post.author(), Relation::Mute))
    {
        return false;
    }
    if(post.group()!=0)
    {
        return users_.visible(viewer, post.author(), false) && groupView_!=nullptr && groupView_(viewer, post.group(), groupContext_);
    }
    return users_.visible(viewer, post.author(), true);
}

DynamicArray<const Post*> PostManager::home(Id viewer, FeedSort sort) const
{
    DynamicArray<const Post*> results;
    for(int i=0;i<posts_.size();i++)
    {
        const Post& post=*posts_[i];
        if(visible(viewer, post) && post.group()==0 &&
            (post.pinned() || (post.author()==viewer && sort!=FeedSort::Following) ||
            users_.has(viewer, post.author(), Relation::Follow)))
        {
            results.push_back(&post);
        }
    }
    sortPosts(results, sort);
    return results;
}

DynamicArray<const Post*> PostManager::explore(Id viewer) const
{
    DynamicArray<const Post*> results;
    for(int i=0;i<posts_.size();i++)
    {
        const Post& post=*posts_[i];
        if(visible(viewer, post) && post.group()==0 && !users_.require(post.author()).isPrivate())
        {
            results.push_back(&post);
        }
    }
    sortPosts(results, FeedSort::Newest);
    return results;
}

DynamicArray<const Post*> PostManager::profile(Id viewer, Id author) const
{
    DynamicArray<const Post*> results;
    for(int i=0;i<posts_.size();i++)
    {
        const Post& post=*posts_[i];
        if(visible(viewer, post) && post.group()==0 && post.author()==author)
        {
            results.push_back(&post);
        }
    }
    sortPosts(results, FeedSort::Newest);
    return results;
}

DynamicArray<const Post*> PostManager::groupFeed(Id viewer, Id group) const
{
    DynamicArray<const Post*> results;
    for(int i=0;i<posts_.size();i++)
    {
        const Post& post=*posts_[i];
        if(visible(viewer, post) && post.group()==group)
        {
            results.push_back(&post);
        }
    }
    sortPosts(results, FeedSort::Newest);
    return results;
}

DynamicArray<const Post*> PostManager::campus(Id viewer, bool notices) const
{
    DynamicArray<const Post*> results;
    for(int i=0;i<posts_.size();i++)
    {
        const Post& post=*posts_[i];
        if(visible(viewer, post) && post.group()==0 &&
            (notices ? post.pinned() : post.type()==PostType::LostFound))
        {
            results.push_back(&post);
        }
    }
    sortPosts(results, FeedSort::Newest);
    return results;
}

DynamicArray<const Post*> PostManager::tagged(Id viewer, const std::string& tag) const
{
    std::string key=lower(tag);
    int found=-1;
    for(int i=0;i<tags_.size();i++)
    {
        if(tags_[i].tag==key)
        {
            found=i;
            break;
        }
    }
    DynamicArray<const Post*> results;
    if(found==-1)
    {
        return results;
    }
    for(int i=0;i<posts_.size();i++)
    {
        const Post& post=*posts_[i];
        if(visible(viewer, post) && post.group()==0 && tags_[found].posts.contains(post.id()))
        {
            results.push_back(&post);
        }
    }
    sortPosts(results, FeedSort::Newest);
    return results;
}

void PostManager::edit(Id actor, Id id, const std::string& caption)
{
    const Post& post=requireVisible(actor, id);
    if(post.author()!=actor)
    {
        throw RuleError("Only the author can edit this post.");
    }
    int idx=findPostIndex(id);
    posts_[idx]->edit(caption);
    rebuildTags();
    Event ev;
    ev.kind=EventKind::Activity;
    ev.actor=actor;
    ev.post=id;
    ev.action="post.edited";
    events_.publish(ev);
}

bool PostManager::mayDelete(Id actor, const Post& post) const
{
    return users_.require(actor).canDeletePost(post.author()) ||
        (post.group()!=0 && groupModerate_!=nullptr && groupModerate_(actor, post.group(), groupContext_));
}

void PostManager::erase(Id actor, Id id, double now)
{
    const Post& post=requireVisible(actor, id);
    if(!mayDelete(actor, post))
    {
        throw RuleError("You cannot delete this post.");
    }
    DeletedPostEntry entry;
    entry.id=id;
    entry.action=DeletePostAction(actor, now);
    deleted_.push_back(entry);
    rebuildTags();
    Event ev;
    ev.kind=EventKind::Activity;
    ev.actor=actor;
    ev.post=id;
    ev.action="post.deleted";
    events_.publish(ev);
}

void PostManager::undo(Id actor, Id id, double now)
{
    int found=findDeletedIndex(id);
    if(found==-1 || !deleted_[found].action.canUndo(actor, now))
    {
        throw RuleError("The undo period has ended.");
    }
    deleted_.eraseAt(found);
    rebuildTags();
    Event ev;
    ev.kind=EventKind::Activity;
    ev.actor=actor;
    ev.post=id;
    ev.action="post.restored";
    events_.publish(ev);
}

void PostManager::eraseNow(Id post)
{
    for(int i=comments_.size()-1;i>=0;i--)
    {
        if(comments_[i].post()==post)
        {
            comments_.eraseAt(i);
        }
    }
    int postIdx=findPostIndex(post);
    if(postIdx!=-1)
    {
        delete posts_[postIdx];
        posts_.eraseAt(postIdx);
    }
    int delIdx=findDeletedIndex(post);
    if(delIdx!=-1)
    {
        deleted_.eraseAt(delIdx);
    }
}

DynamicArray<Id> PostManager::expire(double now)
{
    DynamicArray<Id> expired;
    for(int i=0;i<deleted_.size();i++)
    {
        if(deleted_[i].action.expired(now))
        {
            expired.push_back(deleted_[i].id);
        }
    }
    for(int i=0;i<expired.size();i++)
    {
        eraseNow(expired[i]);
    }
    return expired;
}

DynamicArray<Id> PostManager::eraseAccount(Id account)
{
    DynamicArray<Id> removed;
    for(int i=0;i<posts_.size();i++)
    {
        if(posts_[i]->author()==account)
        {
            removed.push_back(posts_[i]->id());
        }
        else
        {
            posts_[i]->setLike(account, false);
            posts_[i]->removeVoter(account);
        }
    }
    for(int i=0;i<removed.size();i++)
    {
        eraseNow(removed[i]);
    }
    for(int i=comments_.size()-1;i>=0;i--)
    {
        if(comments_[i].author()==account)
        {
            Id id=comments_[i].id();
            Id parent=comments_[i].parent();
            for(int j=0;j<comments_.size();j++)
            {
                if(comments_[j].parent()==id)
                {
                    comments_[j].reparent(parent);
                }
            }
            comments_.eraseAt(i);
        }
        else
        {
            comments_[i].setLike(account, false);
        }
    }
    rebuildTags();
    return removed;
}

DynamicArray<Id> PostManager::eraseGroup(Id group)
{
    DynamicArray<Id> removed;
    for(int i=0;i<posts_.size();i++)
    {
        if(posts_[i]->group()==group)
        {
            removed.push_back(posts_[i]->id());
        }
    }
    for(int i=0;i<removed.size();i++)
    {
        eraseNow(removed[i]);
    }
    rebuildTags();
    return removed;
}

void PostManager::like(Id actor, Id post, bool state)
{
    const Post& value=requireVisible(actor, post);
    int idx=findPostIndex(post);
    if(!posts_[idx]->setLike(actor, state))
    {
        return;
    }
    Event ev;
    ev.kind=state ? EventKind::Like : EventKind::Activity;
    ev.actor=actor;
    ev.receiver=value.author();
    ev.post=post;
    ev.action=state ? "post.liked" : "post.unliked";
    events_.publish(ev);
}

void PostManager::vote(Id actor, Id post, int option)
{
    requireVisible(actor, post);
    users_.require(actor);
    int idx=findPostIndex(post);
    posts_[idx]->vote(actor, option);
    Event ev;
    ev.kind=EventKind::Activity;
    ev.actor=actor;
    ev.post=post;
    ev.action="post.voted";
    events_.publish(ev);
}

void PostManager::claim(Id actor, Id post)
{
    requireVisible(actor, post);
    int idx=findPostIndex(post);
    posts_[idx]->claim(actor);
    Event ev;
    ev.kind=EventKind::Activity;
    ev.actor=actor;
    ev.post=post;
    ev.action="item.claimed";
    events_.publish(ev);
}

Id PostManager::addComment(Id actor, Id post, Id parent, const std::string& text)
{
    const Post& value=requireVisible(actor, post);
    if(nextComment_==0xffffffffu)
    {
        throw RuleError("No comment IDs remain.");
    }
    const Comment* replyTo=comment(parent);
    if(parent!=0 && (replyTo==nullptr || replyTo->post()!=post || !commentVisible(actor, *replyTo, value)))
    {
        throw RuleError("That reply destination is unavailable.");
    }
    const Comment* root=replyTo;
    unsigned int depth=0;
    while(root!=nullptr)
    {
        depth++;
        if(depth>=64)
        {
            break;
        }
        root=comment(root->parent());
    }
    if(depth>=64)
    {
        throw RuleError("The reply thread has reached 64 levels.");
    }
    Id id=nextComment_;
    comments_.push_back(Comment(id, post, actor, parent, text));
    nextComment_++;
    bool restricted=users_.has(value.author(), actor, Relation::Restrict);
    Id receiver=(restricted || replyTo==nullptr) ? value.author() : replyTo->author();
    Event ev;
    ev.kind=parent!=0 ? EventKind::Reply : EventKind::Comment;
    ev.actor=actor;
    ev.receiver=receiver;
    ev.post=post;
    ev.subject=id;
    ev.action=parent!=0 ? "comment.replied" : "comment.created";
    events_.publish(ev);
    return id;
}

const Comment* PostManager::comment(Id id) const
{
    int idx=findCommentIndex(id);
    return idx==-1 ? nullptr : &comments_[idx];
}

bool PostManager::commentVisible(Id viewer, const Comment& c, const Post& post) const
{
    for(const Comment* cursor=&c;cursor!=nullptr;cursor=comment(cursor->parent()))
    {
        if(!users_.commentVisible(viewer, cursor->author(), post.author()))
        {
            return false;
        }
    }
    return true;
}

DynamicArray<const Comment*> PostManager::replies(Id viewer, Id post, Id parent) const
{
    const Post& owner=requireVisible(viewer, post);
    DynamicArray<const Comment*> results;
    for(int i=0;i<comments_.size();i++)
    {
        const Comment& c=comments_[i];
        if(c.post()==post && c.parent()==parent && commentVisible(viewer, c, owner))
        {
            results.push_back(&c);
        }
    }
    return results;
}

int PostManager::commentCount(Id viewer, Id post) const
{
    const Post& owner=requireVisible(viewer, post);
    int total=0;
    for(int i=0;i<comments_.size();i++)
    {
        if(comments_[i].post()==post && commentVisible(viewer, comments_[i], owner))
        {
            total++;
        }
    }
    return total;
}

void PostManager::deleteComment(Id actor, Id id)
{
    const Comment* c=comment(id);
    if(c==nullptr || c->author()!=actor)
    {
        throw RuleError("You can delete your own comments.");
    }
    requireVisible(actor, c->post());
    Id post=c->post();
    Id parent=c->parent();
    for(int i=0;i<comments_.size();i++)
    {
        if(comments_[i].parent()==id)
        {
            comments_[i].reparent(parent);
        }
    }
    int idx=findCommentIndex(id);
    if(idx!=-1)
    {
        comments_.eraseAt(idx);
    }
    Event ev;
    ev.kind=EventKind::Activity;
    ev.actor=actor;
    ev.post=post;
    ev.subject=id;
    ev.action="comment.deleted";
    events_.publish(ev);
}

void PostManager::likeComment(Id actor, Id id, bool state)
{
    const Comment* c=comment(id);
    if(c==nullptr || !commentVisible(actor, *c, requireVisible(actor, c->post())))
    {
        throw RuleError("This comment is unavailable.");
    }
    int idx=findCommentIndex(id);
    if(!comments_[idx].setLike(actor, state))
    {
        return;
    }
    Event ev;
    ev.kind=state ? EventKind::Like : EventKind::Activity;
    ev.actor=actor;
    ev.receiver=c->author();
    ev.post=c->post();
    ev.subject=id;
    ev.action=state ? "comment.liked" : "comment.unliked";
    events_.publish(ev);
}

void PostManager::rebuildTags()
{
    tags_.clear();
    for(int i=0;i<posts_.size();i++)
    {
        const Post* post=posts_[i];
        if(pending(post->id()) || post->group()!=0)
        {
            continue;
        }
        DynamicArray<Link> parsed=TextParser::links(post->caption());
        for(int k=0;k<parsed.size();k++)
        {
            if(parsed[k].prefix!='#')
            {
                continue;
            }
            const std::string& token=parsed[k].token;
            int tagPos=0;
            while(tagPos<tags_.size() && tags_[tagPos].tag<token)
            {
                tagPos++;
            }
            if(tagPos==tags_.size() || tags_[tagPos].tag!=token)
            {
                TagEntry entry;
                entry.tag=token;
                tags_.insertAt(tagPos, entry);
            }
            DynamicArray<Id>& list=tags_[tagPos].posts;
            int idPos=0;
            while(idPos<list.size() && list[idPos]<post->id())
            {
                idPos++;
            }
            if(idPos==list.size() || list[idPos]!=post->id())
            {
                list.insertAt(idPos, post->id());
            }
        }
    }
}

void PostManager::loadPosts(const FileManager& files)
{
    PostLoadState state;
    state.users=&users_;
    state.next=nextPost_;
    try
    {
        files.readRecords("posts.dat", decodePostRecord, &state);
    }
    catch(...)
    {
        deletePosts(state.posts);
        throw;
    }
    deletePosts(posts_);
    posts_=state.posts;
    nextPost_=state.next;
    rebuildTags();
}

void PostManager::loadComments(const FileManager& files)
{
    CommentLoadState state;
    state.posts=&posts_;
    state.users=&users_;
    state.next=nextComment_;
    files.readRecords("comments.dat", decodeCommentRecord, &state);
    for(int i=0;i<state.comments.size();i++)
    {
        Id parentId=state.comments[i].parent();
        bool validParent=false;
        for(int j=0;j<state.comments.size();j++)
        {
            if(state.comments[j].id()==parentId && state.comments[j].post()==state.comments[i].post())
            {
                validParent=true;
                break;
            }
        }
        if(!validParent)
        {
            state.comments[i].reparent(0);
        }
    }
    comments_=state.comments;
    nextComment_=state.next;
}

void PostManager::validateTags(const FileManager& files) const
{
    if(files.readText("tags.txt")!=renderTags(tags_))
    {
        throw DataError("tags.txt does not match posts and was rebuilt.");
    }
}

void PostManager::save(const FileManager& files) const
{
    DynamicArray<const Serializable*> records;
    for(int i=0;i<posts_.size();i++)
    {
        if(!pending(posts_[i]->id()))
        {
            records.push_back(posts_[i]);
        }
    }
    files.writeRecords("posts.dat", records);
    records.clear();
    for(int i=0;i<comments_.size();i++)
    {
        if(!pending(comments_[i].post()))
        {
            records.push_back(&comments_[i]);
        }
    }
    files.writeRecords("comments.dat", records);
    files.text("tags.txt", renderTags(tags_));
}
