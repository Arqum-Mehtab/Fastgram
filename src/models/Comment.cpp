#include "Comment.h"
#include "core/Error.h"
#include "core/Reader.h"
#include "core/TextParser.h"
#include "core/Writer.h"

Comment::Comment(Id id, Id post, Id author, Id parent, const std::string& text, Time time)
    : id_(id), post_(post), author_(author), parent_(parent), text_(text), time_(time)
{
    if(id==0 || post==0 || author==0 || (parent!=0 && parent>=id))
    {
        throw RuleError("Invalid comment identity.");
    }
    if(textLength(text)>300 || text.find_first_not_of(" \t\r\n")==std::string::npos)
    {
        throw RuleError("Enter a comment with 1-300 characters.");
    }
}

void Comment::write(Writer& out) const
{
    out.number(id_);
    out.number(post_);
    out.number(author_);
    out.number(parent_);
    out.wide(static_cast<unsigned long long>(time_.seconds()));
    out.text(text_);
    writeLikes(out);
}

void Comment::read(Reader& in)
{
    Id id=in.number();
    Id post=in.number();
    Id author=in.number();
    Id parent=in.number();
    unsigned long long time=in.wide();
    if(time>253402300799ull)
    {
        throw DataError("Invalid comment date");
    }
    *this=Comment(id, post, author, parent, in.text(300*4), Time(static_cast<long long>(time)));
    readLikes(in);
}
