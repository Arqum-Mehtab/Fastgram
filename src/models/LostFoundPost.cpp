#include "LostFoundPost.h"
#include "core/Error.h"
#include "core/Reader.h"
#include "core/TextParser.h"
#include "core/Writer.h"

void LostFoundPost::claim(Id actor)
{
    if(!canClaim(actor))
    {
        throw RuleError("Only the author can mark an open item as claimed.");
    }
    claimed_=true;
}

void LostFoundPost::setContent(const PostDraft& data)
{
    if(textLength(data.title)>64 || textLength(data.place)>64 ||
        data.title.find_first_not_of(" \t")==std::string::npos ||
        data.place.find_first_not_of(" \t")==std::string::npos)
    {
        throw RuleError("Enter an item and place (1-64 characters each).");
    }
    title_=data.title;
    place_=data.place;
    found_=data.found;
}

void LostFoundPost::writeContent(Writer& out) const
{
    out.text(title_);
    out.text(place_);
    out.flag(found_);
    out.flag(claimed_);
}

void LostFoundPost::readContent(Reader& in)
{
    PostDraft data;
    data.title=in.text(64*4);
    data.place=in.text(64*4);
    data.found=in.flag();
    setContent(data);
    claimed_=in.flag();
}
