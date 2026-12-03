#include "Post.h"
#include "core/Error.h"
#include "core/Reader.h"
#include "core/TextParser.h"
#include "core/Writer.h"

const DynamicArray<std::string>& Post::images() const
{
    static const DynamicArray<std::string> empty;
    return empty;
}

const DynamicArray<std::string>& Post::options() const
{
    static const DynamicArray<std::string> empty;
    return empty;
}

void Post::vote(Id, int)
{
    throw RuleError("This post has no poll.");
}

void Post::claim(Id)
{
    throw RuleError("This item cannot be claimed.");
}

void Post::validateImage(const std::string& key)
{
    if(key.size()<5 || key.size()>150 || key==".." ||
        key.find_first_of("/\\:\r\n")!=std::string::npos)
    {
        throw RuleError("Choose a valid managed image.");
    }
}

void Post::initialize(Id id, Id author, const PostDraft& data, Time time)
{
    if(id==0 || author==0)
    {
        throw RuleError("Invalid post identity.");
    }
    id_=id;
    author_=author;
    group_=data.group;
    time_=time;
    edit(data.caption);
    setContent(data);
}

void Post::edit(const std::string& caption)
{
    if(textLength(caption)>200)
    {
        throw RuleError("Captions are limited to 200 characters.");
    }
    if(needsCaption() && caption.find_first_not_of(" \t\r\n")==std::string::npos)
    {
        throw RuleError("Enter text before publishing.");
    }
    caption_=caption;
}

void Post::write(Writer& out) const
{
    out.number(id_);
    out.number(author_);
    out.number(group_);
    out.wide(static_cast<unsigned long long>(time_.seconds()));
    out.text(caption_);
    writeLikes(out);
    writeContent(out);
}

void Post::read(Reader& in)
{
    id_=in.number();
    author_=in.number();
    group_=in.number();
    unsigned long long seconds=in.wide();
    if(id_==0 || author_==0 || seconds>253402300799ull)
    {
        throw DataError("Invalid post identity or date");
    }
    time_=Time(static_cast<long long>(seconds));
    edit(in.text(200*4));
    readLikes(in);
    readContent(in);
}
