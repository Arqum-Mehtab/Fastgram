#pragma once

#include "Likeable.h"
#include "core/Reader.h"
#include "core/Serializable.h"
#include "core/Time.h"
#include "core/Writer.h"
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>

using namespace std;

enum PostType : uint8_t {
    POST_PHOTO = 1,
    POST_TEXT,
    POST_CAROUSEL,
    POST_POLL,
    POST_NOTICE,
    POST_LOST_FOUND
};

struct PostDraft {
    PostType type = POST_TEXT;
    string caption;
    string title;
    string place;
    string* images = nullptr;
    size_t imageCount = 0;
    string* options = nullptr;
    size_t optionCount = 0;
    Id group = 0;
    bool found = false;
};

class Post : public Serializable, public Likeable {
public:
    virtual ~Post() = default;

    Id id() const override {
        return postId;
    }
    Id author() const {
        return authorId;
    }
    Id group() const {
        return groupId;
    }
    Time time() const {
        return createdTime;
    }
    const string& caption() const {
        return postCaption;
    }

    virtual PostType type() const = 0;
    virtual const char* kind() const = 0;
    virtual bool pinned() const {
        return false;
    }
    virtual void vote(Id voterId, size_t optionIndex);
    virtual void claim(Id claimantId);
    virtual void removeVoter(Id voterId) {
        (void)voterId;
    }
    virtual const string* images(size_t& count) const;
    virtual const string* options(size_t& count) const;
    virtual size_t votes(size_t optionIndex) const {
        (void)optionIndex;
        return 0;
    }
    virtual bool voted(Id voterId) const {
        (void)voterId;
        return false;
    }
    virtual string title() const {
        return {};
    }
    virtual string state() const {
        return {};
    }
    virtual bool canClaim(Id claimantId) const {
        (void)claimantId;
        return false;
    }

    void initialize(Id newPostId, Id authorAccountId, const PostDraft& draftData, Time createdTimestamp);
    void edit(string_view updatedCaption);
    uint8_t tag() const override {
        return static_cast<uint8_t>(type());
    }
    void write(Writer& outputWriter) const override;
    void read(Reader& inputReader) override;

    friend bool operator<(const Post& firstPost, const Post& secondPost) {
        return firstPost.createdTime == secondPost.createdTime
            ? firstPost.postId < secondPost.postId
            : firstPost.createdTime < secondPost.createdTime;
    }

protected:
    virtual bool needsCaption() const {
        return true;
    }
    virtual void setContent(const PostDraft& draftData) {
        (void)draftData;
    }
    virtual void writeContent(Writer& outputWriter) const {
        (void)outputWriter;
    }
    virtual void readContent(Reader& inputReader) {
        (void)inputReader;
    }
    static void validateImage(string_view imageKey);

private:
    Id postId = 0;
    Id authorId = 0;
    Id groupId = 0;
    Time createdTime;
    string postCaption;
};