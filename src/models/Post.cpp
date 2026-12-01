#include "Post.h"
#include "core/Error.h"
#include "core/Reader.h"
#include "core/TextParser.h"
#include "core/Writer.h"

using namespace std;

const string* Post::images(size_t& count) const {
    static const string emptyImages[1];
    count = 0;
    return emptyImages;
}

const string* Post::options(size_t& count) const {
    static const string emptyOptions[1];
    count = 0;
    return emptyOptions;
}

void Post::vote(Id voterId, size_t optionIndex) {
    (void)voterId;
    (void)optionIndex;
    throw RuleError("This post has no poll.");
}

void Post::claim(Id claimantId) {
    (void)claimantId;
    throw RuleError("This item cannot be claimed.");
}

void Post::validateImage(string_view imageKey) {
    if (imageKey.size() < 5 || imageKey.size() > 150 || imageKey == ".." ||
        imageKey.find_first_of("/\\:\r\n") != string_view::npos) {
        throw RuleError("Choose a valid managed image.");
    }
}

void Post::initialize(Id newPostId, Id authorAccountId, const PostDraft& draftData, Time createdTimestamp) {
    if (!newPostId || !authorAccountId) {
        throw RuleError("Invalid post identity.");
    }
    postId = newPostId;
    authorId = authorAccountId;
    groupId = draftData.group;
    createdTime = createdTimestamp;
    edit(draftData.caption);
    setContent(draftData);
}

void Post::edit(string_view updatedCaption) {
    if (textLength(updatedCaption) > 200) {
        throw RuleError("Captions are limited to 200 characters.");
    }
    if (needsCaption() && updatedCaption.find_first_not_of(" \t\r\n") == string_view::npos) {
        throw RuleError("Enter text before publishing.");
    }
    postCaption = updatedCaption;
}

void Post::write(Writer& outputWriter) const {
    outputWriter.number(postId);
    outputWriter.number(authorId);
    outputWriter.number(groupId);
    outputWriter.wide(static_cast<uint64_t>(createdTime.seconds()));
    outputWriter.text(postCaption);
    writeLikes(outputWriter);
    writeContent(outputWriter);
}

void Post::read(Reader& inputReader) {
    postId = inputReader.number();
    authorId = inputReader.number();
    groupId = inputReader.number();
    const uint64_t rawSeconds = inputReader.wide();
    if (!postId || !authorId || rawSeconds > 253402300799ull) {
        throw DataError("Invalid post identity or date");
    }
    createdTime = Time(static_cast<int64_t>(rawSeconds));
    edit(inputReader.text(200 * 4));
    readLikes(inputReader);
    readContent(inputReader);
}