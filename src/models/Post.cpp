#include "Post.h"
#include "core/Error.h"
#include "core/Reader.h"
#include "core/TextParser.h"
#include "core/Writer.h"

namespace ftg {
const std::vector<std::string>& Post::images() const { static const std::vector<std::string> empty; return empty; }
const std::vector<std::string>& Post::options() const { static const std::vector<std::string> empty; return empty; }
void Post::vote(Id, std::size_t) { throw RuleError("This post has no poll."); }
void Post::claim(Id) { throw RuleError("This item cannot be claimed."); }
void Post::validateImage(std::string_view key) {
    if (key.size() < 5 || key.size() > 150 || key == ".." ||
        key.find_first_of("/\\:\r\n") != std::string_view::npos) throw RuleError("Choose a valid managed image.");
}
void Post::initialize(Id id, Id author, const PostDraft& data, Time time) {
    if (!id || !author) throw RuleError("Invalid post identity.");
    id_ = id; author_ = author; group_ = data.group; time_ = time;
    edit(data.caption);
    setContent(data);
}
void Post::edit(std::string_view caption) {
    if (textLength(caption) > 200) throw RuleError("Captions are limited to 200 characters.");
    if (needsCaption() && caption.find_first_not_of(" \t\r\n") == std::string_view::npos)
        throw RuleError("Enter text before publishing.");
    caption_ = caption;
}
void Post::write(Writer& out) const {
    out.number(id_); out.number(author_); out.number(group_);
    out.wide(static_cast<std::uint64_t>(time_.seconds()));
    out.text(caption_);
    writeLikes(out);
    writeContent(out);
}
void Post::read(Reader& in) {
    id_ = in.number(); author_ = in.number(); group_ = in.number();
    const auto seconds = in.wide();
    if (!id_ || !author_ || seconds > 253402300799ull) throw DataError("Invalid post identity or date");
    time_ = Time(static_cast<std::int64_t>(seconds));
    edit(in.text(200 * 4));
    readLikes(in);
    readContent(in);
}
}
