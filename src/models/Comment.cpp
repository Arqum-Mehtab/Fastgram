#include "Comment.h"
#include "core/Error.h"
#include "core/Reader.h"
#include "core/TextParser.h"
#include "core/Writer.h"

namespace ftg {
Comment::Comment(Id id, Id post, Id author, Id parent, std::string_view text, Time time)
    : id_(id), post_(post), author_(author), parent_(parent), text_(text), time_(time) {
    if (!id || !post || !author || (parent && parent >= id)) throw RuleError("Invalid comment identity.");
    if (textLength(text) > 300 || text.find_first_not_of(" \t\r\n") == std::string_view::npos)
        throw RuleError("Enter a comment with 1-300 characters.");
}
void Comment::write(Writer& out) const {
    out.number(id_); out.number(post_); out.number(author_); out.number(parent_);
    out.wide(static_cast<std::uint64_t>(time_.seconds()));
    out.text(text_);
    writeLikes(out);
}
void Comment::read(Reader& in) {
    const auto id = in.number(), post = in.number(), author = in.number(), parent = in.number();
    const auto time = in.wide();
    if (time > 253402300799ull) throw DataError("Invalid comment date");
    *this = Comment(id, post, author, parent, in.text(300 * 4), Time(static_cast<std::int64_t>(time)));
    readLikes(in);
}
}
