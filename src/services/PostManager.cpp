#include "PostManager.h"
#include "FileManager.h"
#include "core/Error.h"
#include "core/Reader.h"
#include "core/RollNumber.h"
#include "core/TextParser.h"
#include "core/Writer.h"
#include "models/PostFactory.h"
#include <cstddef>
#include <cstdint>
#include <new>
#include <string>
#include <string_view>

using namespace std;

Post* clonePost(const Post* source) {
    if (!source) {
        return nullptr;
    }
    Writer buffer;
    source->write(buffer);
    Reader input(buffer.bytes());
    Post* copy = PostFactory::make(source->type());
    copy->read(input);
    return copy;
}

bool comesBefore(const Post* first, const Post* second, FeedSort order) {
    if (first->pinned() != second->pinned()) {
        return first->pinned();
    }
    if (order == Oldest) {
        return first->id() < second->id();
    }
    return first->id() > second->id();
}

void sortPosts(const Post** items, size_t count, FeedSort order) {
    for (size_t i = 1; i < count; ++i) {
        const Post* key = items[i];
        size_t j = i;
        while (j > 0 && comesBefore(key, items[j - 1], order)) {
            items[j] = items[j - 1];
            --j;
        }
        items[j] = key;
    }
}

void appendPostEntry(PostEntry*& entries, size_t& count, Id id, Post* post) {
    PostEntry* grown = new PostEntry[count + 1];
    for (size_t i = 0; i < count; ++i) {
        grown[i] = entries[i];
    }
    grown[count].postId = id;
    grown[count].post = post;
    delete[] entries;
    entries = grown;
    ++count;
}

void appendCommentEntry(CommentEntry*& entries, size_t& count, Id id, const Comment& comment) {
    CommentEntry* grown = new CommentEntry[count + 1];
    for (size_t i = 0; i < count; ++i) {
        grown[i] = entries[i];
    }
    grown[count].commentId = id;
    grown[count].comment = comment;
    delete[] entries;
    entries = grown;
    ++count;
}

void destroyDeletedEntries(DeletedPostEntry* entries, size_t count) {
    for (size_t i = 0; i < count; ++i) {
        entries[i].~DeletedPostEntry();
    }
    ::operator delete(entries);
}

void appendDeletedEntry(DeletedPostEntry*& entries, size_t& count, Id id, const DeletePostAction& action) {
    for (size_t i = 0; i < count; ++i) {
        if (entries[i].postId == id) {
            entries[i].action = action;
            return;
        }
    }
    DeletedPostEntry* grown = static_cast<DeletedPostEntry*>(::operator new(sizeof(DeletedPostEntry) * (count + 1)));
    for (size_t i = 0; i < count; ++i) {
        new (grown + i) DeletedPostEntry{ entries[i].postId, entries[i].action };
    }
    new (grown + count) DeletedPostEntry{ id, action };
    destroyDeletedEntries(entries, count);
    entries = grown;
    ++count;
}

void removeDeletedAt(DeletedPostEntry*& entries, size_t& count, size_t index) {
    if (count <= 1) {
        destroyDeletedEntries(entries, count);
        entries = nullptr;
        count = 0;
        return;
    }
    DeletedPostEntry* shrunk = static_cast<DeletedPostEntry*>(::operator new(sizeof(DeletedPostEntry) * (count - 1)));
    for (size_t i = 0, out = 0; i < count; ++i) {
        if (i != index) {
            new (shrunk + out) DeletedPostEntry{ entries[i].postId, entries[i].action };
            ++out;
        }
    }
    destroyDeletedEntries(entries, count);
    entries = shrunk;
    --count;
}

void insertTagPost(TagEntry*& tags, size_t& tagCount, const string& tagName, Id postId) {
    size_t tagIndex = 0;
    while (tagIndex < tagCount && tags[tagIndex].tagName < tagName) {
        ++tagIndex;
    }

    if (tagIndex == tagCount || tags[tagIndex].tagName != tagName) {
        TagEntry* grownTags = new TagEntry[tagCount + 1];
        for (size_t i = 0; i < tagIndex; ++i) {
            grownTags[i] = tags[i];
        }
        grownTags[tagIndex].tagName = tagName;
        grownTags[tagIndex].postIds = new Id[1]{ postId };
        grownTags[tagIndex].postCount = 1;
        for (size_t i = tagIndex; i < tagCount; ++i) {
            grownTags[i + 1] = tags[i];
        }
        delete[] tags;
        tags = grownTags;
        ++tagCount;
        return;
    }

    TagEntry& entry = tags[tagIndex];
    size_t idIndex = 0;
    while (idIndex < entry.postCount && entry.postIds[idIndex] < postId) {
        ++idIndex;
    }
    if (idIndex < entry.postCount && entry.postIds[idIndex] == postId) {
        return;
    }

    Id* grownIds = new Id[entry.postCount + 1];
    for (size_t i = 0; i < idIndex; ++i) {
        grownIds[i] = entry.postIds[i];
    }
    grownIds[idIndex] = postId;
    for (size_t i = idIndex; i < entry.postCount; ++i) {
        grownIds[i + 1] = entry.postIds[i];
    }
    delete[] entry.postIds;
    entry.postIds = grownIds;
    ++entry.postCount;
}

string renderTags(const TagEntry* tags, size_t tagCount) {
    string output;
    for (size_t i = 0; i < tagCount; ++i) {
        output += '#';
        output += tags[i].tagName;
        for (size_t j = 0; j < tags[i].postCount; ++j) {
            output += ' ';
            output += to_string(tags[i].postIds[j]);
        }
        output += '\n';
    }
    return output;
}

template <typename Filter>
const Post** filterPosts(
    const PostManager& manager,
    const PostEntry* entries,
    size_t entryCount,
    Id viewer,
    Filter accept,
    FeedSort order,
    size_t& count
) {
    count = 0;
    size_t capacity = 0;
    const Post** results = nullptr;

    for (size_t i = 0; i < entryCount; ++i) {
        const Post* post = entries[i].post;
        if (!post || !manager.visible(viewer, *post) || !accept(*post)) {
            continue;
        }
        if (count == capacity) {
            size_t newCapacity = capacity == 0 ? 8 : capacity * 2;
            const Post** grown = new const Post * [newCapacity];
            for (size_t j = 0; j < count; ++j) {
                grown[j] = results[j];
            }
            delete[] results;
            results = grown;
            capacity = newCapacity;
        }
        results[count++] = post;
    }

    sortPosts(results, count, order);
    return results;
}

PostManager::PostManager(UserManager& users, EventBus& events, Id& nextPost, Id& nextComment)
    : users(users), events(events), nextPostId(nextPost), nextCommentId(nextComment) {
}

PostManager::~PostManager() {
    clearEntries();
}

PostManager::PostManager(const PostManager& otherManager)
    : users(otherManager.users),
    events(otherManager.events),
    nextPostId(otherManager.nextPostId),
    nextCommentId(otherManager.nextCommentId),
    groupView(otherManager.groupView),
    groupModerate(otherManager.groupModerate) {
    if (otherManager.postCount > 0) {
        postEntries = new PostEntry[otherManager.postCount];
        postCount = otherManager.postCount;
        for (size_t i = 0; i < postCount; ++i) {
            postEntries[i].postId = otherManager.postEntries[i].postId;
            postEntries[i].post = clonePost(otherManager.postEntries[i].post);
        }
    }
    if (otherManager.commentCountStored > 0) {
        commentEntries = new CommentEntry[otherManager.commentCountStored];
        commentCountStored = otherManager.commentCountStored;
        for (size_t i = 0; i < commentCountStored; ++i) {
            commentEntries[i] = otherManager.commentEntries[i];
        }
    }
    if (otherManager.deletedCount > 0) {
        deletedEntries = static_cast<DeletedPostEntry*>(::operator new(sizeof(DeletedPostEntry) * otherManager.deletedCount));
        deletedCount = otherManager.deletedCount;
        for (size_t i = 0; i < deletedCount; ++i) {
            new (deletedEntries + i) DeletedPostEntry{ otherManager.deletedEntries[i].postId, otherManager.deletedEntries[i].action };
        }
    }
    if (otherManager.tagCount > 0) {
        tagEntries = new TagEntry[otherManager.tagCount];
        tagCount = otherManager.tagCount;
        for (size_t i = 0; i < tagCount; ++i) {
            tagEntries[i].tagName = otherManager.tagEntries[i].tagName;
            tagEntries[i].postCount = otherManager.tagEntries[i].postCount;
            if (tagEntries[i].postCount > 0) {
                tagEntries[i].postIds = new Id[tagEntries[i].postCount];
                for (size_t j = 0; j < tagEntries[i].postCount; ++j) {
                    tagEntries[i].postIds[j] = otherManager.tagEntries[i].postIds[j];
                }
            }
        }
    }
}

PostManager& PostManager::operator=(const PostManager& otherManager) {
    if (this == &otherManager) {
        return *this;
    }

    PostManager copy(otherManager);
    clearEntries();

    postEntries = copy.postEntries;
    postCount = copy.postCount;
    copy.postEntries = nullptr;
    copy.postCount = 0;

    commentEntries = copy.commentEntries;
    commentCountStored = copy.commentCountStored;
    copy.commentEntries = nullptr;
    copy.commentCountStored = 0;

    deletedEntries = copy.deletedEntries;
    deletedCount = copy.deletedCount;
    copy.deletedEntries = nullptr;
    copy.deletedCount = 0;

    tagEntries = copy.tagEntries;
    tagCount = copy.tagCount;
    copy.tagEntries = nullptr;
    copy.tagCount = 0;

    groupView = otherManager.groupView;
    groupModerate = otherManager.groupModerate;
    return *this;
}

void PostManager::clearEntries() {
    for (size_t i = 0; i < postCount; ++i) {
        delete postEntries[i].post;
    }
    delete[] postEntries;
    postEntries = nullptr;
    postCount = 0;

    delete[] commentEntries;
    commentEntries = nullptr;
    commentCountStored = 0;

    destroyDeletedEntries(deletedEntries, deletedCount);
    deletedEntries = nullptr;
    deletedCount = 0;

    for (size_t i = 0; i < tagCount; ++i) {
        delete[] tagEntries[i].postIds;
    }
    delete[] tagEntries;
    tagEntries = nullptr;
    tagCount = 0;
}

void PostManager::groupAccess(GroupAccessCheck canView, GroupAccessCheck canModerate) {
    groupView = canView;
    groupModerate = canModerate;
}

Id PostManager::create(Id author, const PostDraft& draft, Time time) {
    const auto& owner = users.require(author);
    if (nextPostId == UINT32_MAX) {
        throw RuleError("No post IDs remain.");
    }
    Post* post = PostFactory::make(draft.type).release();
    if (post->pinned() && (!owner.canNotice() || draft.group)) {
        delete post;
        throw RuleError("Only Faculty, Society and Admin accounts can publish campus notices.");
    }
    if (draft.group && (!groupView || !groupView(author, draft.group))) {
        delete post;
        throw RuleError("You are not a member of this study group.");
    }
    post->initialize(nextPostId, author, draft, time);
    const Id id = nextPostId++;
    const bool notice = post->pinned();
    appendPostEntry(postEntries, postCount, id, post);
    rebuildTags();
    events.publish({ notice ? EventKind::Notice : EventKind::Activity, author, 0, id, 0, "post.created" });
    return id;
}

bool PostManager::pending(Id post) const {
    for (size_t i = 0; i < deletedCount; ++i) {
        if (deletedEntries[i].postId == post) {
            return true;
        }
    }
    return false;
}

const Post* PostManager::get(Id id) const {
    if (pending(id)) {
        return nullptr;
    }
    for (size_t i = 0; i < postCount; ++i) {
        if (postEntries[i].postId == id) {
            return postEntries[i].post;
        }
    }
    return nullptr;
}

const Post& PostManager::requireVisible(Id viewer, Id id) const {
    const Post* post = get(id);
    if (!post || !visible(viewer, *post)) {
        throw RuleError("This post is unavailable.");
    }
    return *post;
}

bool PostManager::visible(Id viewer, const Post& post) const {
    if (pending(post.id()) || users.has(viewer, post.author(), Relation::Mute)) {
        return false;
    }
    if (post.group()) {
        return users.visible(viewer, post.author(), false) && groupView && groupView(viewer, post.group());
    }
    return users.visible(viewer, post.author(), true);
}

const Post** PostManager::matching(Id viewer, PostPredicate accept, FeedSort order, size_t& count) const {
    return filterPosts(*this, postEntries, postCount, viewer, accept, order, count);
}

const Post** PostManager::home(Id viewer, FeedSort sort, size_t& count) const {
    return filterPosts(*this, postEntries, postCount, viewer, [&](const Post& post) {
        return !post.group() && (post.pinned() || post.author() == viewer ||
            users.has(viewer, post.author(), Relation::Follow));
        }, sort, count);
}

const Post** PostManager::explore(Id viewer, size_t& count) const {
    return filterPosts(*this, postEntries, postCount, viewer, [&](const Post& post) {
        return !post.group() && !users.require(post.author()).isPrivate();
        }, Newest, count);
}

const Post** PostManager::profile(Id viewer, Id author, size_t& count) const {
    return filterPosts(*this, postEntries, postCount, viewer, [&](const Post& post) {
        return !post.group() && post.author() == author;
        }, Newest, count);
}

const Post** PostManager::groupFeed(Id viewer, Id group, size_t& count) const {
    return filterPosts(*this, postEntries, postCount, viewer, [&](const Post& post) {
        return post.group() == group;
        }, Newest, count);
}

const Post** PostManager::campus(Id viewer, bool notices, size_t& count) const {
    return filterPosts(*this, postEntries, postCount, viewer, [&](const Post& post) {
        return !post.group() && (notices ? post.pinned() : post.type() == PostType::Lost);
        }, Newest, count);
}

const Post** PostManager::tagged(Id viewer, string_view tag, size_t& count) const {
    const string normalized = lower(tag);
    const TagEntry* found = nullptr;
    for (size_t i = 0; i < tagCount; ++i) {
        if (tagEntries[i].tagName == normalized) {
            found = &tagEntries[i];
            break;
        }
    }
    if (!found) {
        count = 0;
        return nullptr;
    }
    return filterPosts(*this, postEntries, postCount, viewer, [&](const Post& post) {
        if (post.group()) {
            return false;
        }
        const Id targetId = post.id();
        for (size_t i = 0; i < found->postCount; ++i) {
            if (found->postIds[i] == targetId) {
                return true;
            }
        }
        return false;
        }, Newest, count);
}

void PostManager::edit(Id actor, Id id, string_view caption) {
    const Post& post = requireVisible(actor, id);
    if (post.author() != actor) {
        throw RuleError("Only the author can edit this post.");
    }
    for (size_t i = 0; i < postCount; ++i) {
        if (postEntries[i].postId == id) {
            postEntries[i].post->edit(caption);
            break;
        }
    }
    rebuildTags();
    events.publish({ EventKind::Activity, actor, 0, id, 0, "post.edited" });
}

bool PostManager::mayDelete(Id actor, const Post& post) const {
    return users.require(actor).canDeletePost(post.author()) ||
        (post.group() && groupModerate && groupModerate(actor, post.group()));
}

void PostManager::erase(Id actor, Id id, double now) {
    const Post& post = requireVisible(actor, id);
    if (!mayDelete(actor, post)) {
        throw RuleError("You cannot delete this post.");
    }
    appendDeletedEntry(deletedEntries, deletedCount, id, DeletePostAction(actor, now));
    rebuildTags();
    events.publish({ EventKind::Activity, actor, 0, id, 0, "post.deleted" });
}

void PostManager::undo(Id actor, Id id, double now) {
    size_t foundIndex = deletedCount;
    for (size_t i = 0; i < deletedCount; ++i) {
        if (deletedEntries[i].postId == id) {
            foundIndex = i;
            break;
        }
    }
    if (foundIndex == deletedCount || !deletedEntries[foundIndex].action.canUndo(actor, now)) {
        throw RuleError("The undo period has ended.");
    }
    removeDeletedAt(deletedEntries, deletedCount, foundIndex);
    rebuildTags();
    events.publish({ EventKind::Activity, actor, 0, id, 0, "post.restored" });
}

void PostManager::eraseNow(Id post) {
    if (commentCountStored > 0) {
        size_t kept = 0;
        for (size_t i = 0; i < commentCountStored; ++i) {
            if (commentEntries[i].comment.post() != post) {
                ++kept;
            }
        }
        if (kept == 0) {
            delete[] commentEntries;
            commentEntries = nullptr;
            commentCountStored = 0;
        }
        else if (kept < commentCountStored) {
            CommentEntry* shrunk = new CommentEntry[kept];
            for (size_t i = 0, out = 0; i < commentCountStored; ++i) {
                if (commentEntries[i].comment.post() != post) {
                    shrunk[out++] = commentEntries[i];
                }
            }
            delete[] commentEntries;
            commentEntries = shrunk;
            commentCountStored = kept;
        }
    }

    for (size_t i = 0; i < postCount; ++i) {
        if (postEntries[i].postId == post) {
            delete postEntries[i].post;
            if (postCount <= 1) {
                delete[] postEntries;
                postEntries = nullptr;
                postCount = 0;
            }
            else {
                PostEntry* shrunk = new PostEntry[postCount - 1];
                for (size_t j = 0, out = 0; j < postCount; ++j) {
                    if (j != i) {
                        shrunk[out++] = postEntries[j];
                    }
                }
                delete[] postEntries;
                postEntries = shrunk;
                --postCount;
            }
            break;
        }
    }

    for (size_t i = 0; i < deletedCount; ++i) {
        if (deletedEntries[i].postId == post) {
            removeDeletedAt(deletedEntries, deletedCount, i);
            break;
        }
    }
}

Id* PostManager::expire(double now, size_t& count) {
    count = 0;
    for (size_t i = 0; i < deletedCount; ++i) {
        if (deletedEntries[i].action.expired(now)) {
            ++count;
        }
    }
    if (count == 0) {
        return nullptr;
    }
    Id* expired = new Id[count];
    size_t writeIndex = 0;
    for (size_t i = 0; i < deletedCount; ++i) {
        if (deletedEntries[i].action.expired(now)) {
            expired[writeIndex++] = deletedEntries[i].postId;
        }
    }
    for (size_t i = 0; i < count; ++i) {
        eraseNow(expired[i]);
    }
    return expired;
}

Id* PostManager::eraseAccount(Id account, size_t& count) {
    count = 0;
    for (size_t i = 0; i < postCount; ++i) {
        if (postEntries[i].post->author() == account) {
            ++count;
        }
        else {
            postEntries[i].post->setLike(account, false);
            postEntries[i].post->removeVoter(account);
        }
    }

    Id* removed = count > 0 ? new Id[count] : nullptr;
    size_t writeIndex = 0;
    for (size_t i = 0; i < postCount; ++i) {
        if (postEntries[i].post->author() == account) {
            removed[writeIndex++] = postEntries[i].postId;
        }
    }
    for (size_t i = 0; i < count; ++i) {
        eraseNow(removed[i]);
    }

    size_t i = 0;
    while (i < commentCountStored) {
        if (commentEntries[i].comment.author() == account) {
            const Id id = commentEntries[i].commentId;
            const Id parent = commentEntries[i].comment.parent();
            for (size_t j = 0; j < commentCountStored; ++j) {
                if (commentEntries[j].comment.parent() == id) {
                    commentEntries[j].comment.reparent(parent);
                }
            }
            if (commentCountStored <= 1) {
                delete[] commentEntries;
                commentEntries = nullptr;
                commentCountStored = 0;
            }
            else {
                CommentEntry* shrunk = new CommentEntry[commentCountStored - 1];
                for (size_t j = 0, out = 0; j < commentCountStored; ++j) {
                    if (j != i) {
                        shrunk[out++] = commentEntries[j];
                    }
                }
                delete[] commentEntries;
                commentEntries = shrunk;
                --commentCountStored;
            }
        }
        else {
            commentEntries[i].comment.setLike(account, false);
            ++i;
        }
    }

    rebuildTags();
    return removed;
}

Id* PostManager::eraseGroup(Id group, size_t& count) {
    count = 0;
    for (size_t i = 0; i < postCount; ++i) {
        if (postEntries[i].post->group() == group) {
            ++count;
        }
    }
    if (count == 0) {
        return nullptr;
    }
    Id* removed = new Id[count];
    size_t writeIndex = 0;
    for (size_t i = 0; i < postCount; ++i) {
        if (postEntries[i].post->group() == group) {
            removed[writeIndex++] = postEntries[i].postId;
        }
    }
    for (size_t i = 0; i < count; ++i) {
        eraseNow(removed[i]);
    }
    rebuildTags();
    return removed;
}

void PostManager::like(Id actor, Id post, bool state) {
    const Post& value = requireVisible(actor, post);
    Post* mutablePost = nullptr;
    for (size_t i = 0; i < postCount; ++i) {
        if (postEntries[i].postId == post) {
            mutablePost = postEntries[i].post;
            break;
        }
    }
    if (!mutablePost || !mutablePost->setLike(actor, state)) {
        return;
    }
    events.publish({ state ? EventKind::Like : EventKind::Activity, actor, value.author(), post, 0, state ? "post.liked" : "post.unliked" });
}

void PostManager::vote(Id actor, Id post, size_t option) {
    requireVisible(actor, post);
    users.require(actor);
    for (size_t i = 0; i < postCount; ++i) {
        if (postEntries[i].postId == post) {
            postEntries[i].post->vote(actor, option);
            break;
        }
    }
    events.publish({ EventKind::Activity, actor, 0, post, 0, "post.voted" });
}

void PostManager::claim(Id actor, Id post) {
    requireVisible(actor, post);
    for (size_t i = 0; i < postCount; ++i) {
        if (postEntries[i].postId == post) {
            postEntries[i].post->claim(actor);
            break;
        }
    }
    events.publish({ EventKind::Activity, actor, 0, post, 0, "item.claimed" });
}

Id PostManager::addComment(Id actor, Id post, Id parent, string_view text) {
    const Post& value = requireVisible(actor, post);
    if (nextCommentId == UINT32_MAX) {
        throw RuleError("No comment IDs remain.");
    }
    const Comment* replyTo = comment(parent);
    if (parent && (!replyTo || replyTo->post() != post || !commentVisible(actor, *replyTo, value))) {
        throw RuleError("That reply destination is unavailable.");
    }
    const Comment* root = replyTo;
    unsigned depth = 0;
    while (root && ++depth < 64) {
        root = comment(root->parent());
    }
    if (depth >= 64) {
        throw RuleError("The reply thread has reached 64 levels.");
    }
    const Id id = nextCommentId;
    appendCommentEntry(commentEntries, commentCountStored, id, Comment(id, post, actor, parent, text));
    ++nextCommentId;
    const bool restricted = users.has(value.author(), actor, Relation::Restrict);
    const Id receiver = restricted || !replyTo ? value.author() : replyTo->author();
    events.publish({ parent ? EventKind::Reply : EventKind::Comment, actor, receiver, post, id, parent ? "comment.replied" : "comment.created" });
    return id;
}

const Comment* PostManager::comment(Id id) const {
    for (size_t i = 0; i < commentCountStored; ++i) {
        if (commentEntries[i].commentId == id) {
            return &commentEntries[i].comment;
        }
    }
    return nullptr;
}

bool PostManager::commentVisible(Id viewer, const Comment& c, const Post& post) const {
    for (const Comment* cursor = &c; cursor; cursor = comment(cursor->parent())) {
        if (!users.commentVisible(viewer, cursor->author(), post.author())) {
            return false;
        }
    }
    return true;
}

const Comment** PostManager::replies(Id viewer, Id post, Id parent, size_t& count) const {
    const Post& owner = requireVisible(viewer, post);
    count = 0;
    size_t capacity = 0;
    const Comment** results = nullptr;

    for (size_t i = 0; i < commentCountStored; ++i) {
        const Comment& c = commentEntries[i].comment;
        if (c.post() == post && c.parent() == parent && commentVisible(viewer, c, owner)) {
            if (count == capacity) {
                size_t newCapacity = capacity == 0 ? 8 : capacity * 2;
                const Comment** grown = new const Comment * [newCapacity];
                for (size_t j = 0; j < count; ++j) {
                    grown[j] = results[j];
                }
                delete[] results;
                results = grown;
                capacity = newCapacity;
            }
            results[count++] = &c;
        }
    }
    return results;
}

size_t PostManager::commentCount(Id viewer, Id post) const {
    const Post& owner = requireVisible(viewer, post);
    size_t total = 0;
    for (size_t i = 0; i < commentCountStored; ++i) {
        const Comment& c = commentEntries[i].comment;
        if (c.post() == post && commentVisible(viewer, c, owner)) {
            ++total;
        }
    }
    return total;
}

void PostManager::deleteComment(Id actor, Id id) {
    const Comment* c = comment(id);
    if (!c || c->author() != actor) {
        throw RuleError("You can delete your own comments.");
    }
    requireVisible(actor, c->post());
    const Id post = c->post();
    const Id parent = c->parent();

    size_t removeIndex = commentCountStored;
    for (size_t i = 0; i < commentCountStored; ++i) {
        if (commentEntries[i].comment.parent() == id) {
            commentEntries[i].comment.reparent(parent);
        }
        if (commentEntries[i].commentId == id) {
            removeIndex = i;
        }
    }

    if (removeIndex < commentCountStored) {
        if (commentCountStored <= 1) {
            delete[] commentEntries;
            commentEntries = nullptr;
            commentCountStored = 0;
        }
        else {
            CommentEntry* shrunk = new CommentEntry[commentCountStored - 1];
            for (size_t i = 0, out = 0; i < commentCountStored; ++i) {
                if (i != removeIndex) {
                    shrunk[out++] = commentEntries[i];
                }
            }
            delete[] commentEntries;
            commentEntries = shrunk;
            --commentCountStored;
        }
    }
    events.publish({ EventKind::Activity, actor, 0, post, id, "comment.deleted" });
}

void PostManager::likeComment(Id actor, Id id, bool state) {
    const Comment* c = comment(id);
    if (!c || !commentVisible(actor, *c, requireVisible(actor, c->post()))) {
        throw RuleError("This comment is unavailable.");
    }
    Comment* mutableComment = nullptr;
    for (size_t i = 0; i < commentCountStored; ++i) {
        if (commentEntries[i].commentId == id) {
            mutableComment = &commentEntries[i].comment;
            break;
        }
    }
    if (!mutableComment || !mutableComment->setLike(actor, state)) {
        return;
    }
    events.publish({ state ? EventKind::Like : EventKind::Activity, actor, c->author(), c->post(), id,
        state ? "comment.liked" : "comment.unliked" });
}

void PostManager::rebuildTags() {
    for (size_t i = 0; i < tagCount; ++i) {
        delete[] tagEntries[i].postIds;
    }
    delete[] tagEntries;
    tagEntries = nullptr;
    tagCount = 0;

    for (size_t i = 0; i < postCount; ++i) {
        if (pending(postEntries[i].postId) || postEntries[i].post->group()) {
            continue;
        }
        LinkList links = TextParser::links(postEntries[i].post->caption());
        for (size_t j = 0; j < links.count; ++j) {
            if (links.items[j].prefix == '#') {
                insertTagPost(tagEntries, tagCount, links.items[j].token, postEntries[i].postId);
            }
        }
        delete[] links.items;
    }
}

void PostManager::loadPosts(const FileManager& files) {
    PostEntry* loaded = nullptr;
    size_t loadedCount = 0;
    Id next = nextPostId;

    files.readRecords("posts.dat", [&](uint8_t tag, Reader& in) {
        Post* post = PostFactory::make(static_cast<PostType>(tag)).release();
        post->read(in);
        const Id id = post->id();
        if (id == UINT32_MAX) {
            delete post;
            throw DataError("Invalid post ID");
        }
        if (id + 1 > next) {
            next = id + 1;
        }
        if (!users.get(post->author())) {
            delete post;
            return;
        }
        for (size_t i = 0; i < loadedCount; ++i) {
            if (loaded[i].postId == id) {
                delete post;
                throw DataError("Duplicate post ID");
            }
        }
        appendPostEntry(loaded, loadedCount, id, post);
        });

    for (size_t i = 0; i < postCount; ++i) {
        delete postEntries[i].post;
    }
    delete[] postEntries;
    postEntries = loaded;
    postCount = loadedCount;
    nextPostId = next;
    rebuildTags();
}

void PostManager::loadComments(const FileManager& files) {
    CommentEntry* loaded = nullptr;
    size_t loadedCount = 0;
    Id next = nextCommentId;

    files.readRecords("comments.dat", [&](uint8_t tag, Reader& in) {
        if (tag != 1) {
            throw DataError("Unknown comment tag");
        }
        Comment loadedComment;
        loadedComment.read(in);
        const Id id = loadedComment.id();
        if (id == UINT32_MAX) {
            throw DataError("Invalid comment ID");
        }
        if (id + 1 > next) {
            next = id + 1;
        }
        if (!get(loadedComment.post()) || !users.get(loadedComment.author())) {
            return;
        }
        for (size_t i = 0; i < loadedCount; ++i) {
            if (loaded[i].commentId == id) {
                throw DataError("Duplicate comment ID");
            }
        }
        appendCommentEntry(loaded, loadedCount, id, loadedComment);
        });

    for (size_t i = 0; i < loadedCount; ++i) {
        const Id parentId = loaded[i].comment.parent();
        bool validParent = false;
        if (parentId != 0) {
            for (size_t j = 0; j < loadedCount; ++j) {
                if (loaded[j].commentId == parentId && loaded[j].comment.post() == loaded[i].comment.post()) {
                    validParent = true;
                    break;
                }
            }
        }
        if (!validParent) {
            loaded[i].comment.reparent(0);
        }
    }

    delete[] commentEntries;
    commentEntries = loaded;
    commentCountStored = loadedCount;
    nextCommentId = next;
}

void PostManager::validateTags(const FileManager& files) const {
    if (files.readText("tags.txt") != renderTags(tagEntries, tagCount)) {
        throw DataError("tags.txt does not match posts and was rebuilt.");
    }
}

void PostManager::save(const FileManager& files) const {
    size_t activePosts = 0;
    for (size_t i = 0; i < postCount; ++i) {
        if (!pending(postEntries[i].postId)) {
            ++activePosts;
        }
    }
    const Serializable** postRecords = activePosts > 0 ? new const Serializable * [activePosts] : nullptr;
    for (size_t i = 0, out = 0; i < postCount; ++i) {
        if (!pending(postEntries[i].postId)) {
            postRecords[out++] = postEntries[i].post;
        }
    }
    files.writeRecords("posts.dat", postRecords, activePosts);
    delete[] postRecords;

    size_t activeComments = 0;
    for (size_t i = 0; i < commentCountStored; ++i) {
        if (!pending(commentEntries[i].comment.post())) {
            ++activeComments;
        }
    }
    const Serializable** commentRecords = activeComments > 0 ? new const Serializable * [activeComments] : nullptr;
    for (size_t i = 0, out = 0; i < commentCountStored; ++i) {
        if (!pending(commentEntries[i].comment.post())) {
            commentRecords[out++] = &commentEntries[i].comment;
        }
    }
    files.writeRecords("comments.dat", commentRecords, activeComments);
    delete[] commentRecords;

    files.text("tags.txt", renderTags(tagEntries, tagCount));
}