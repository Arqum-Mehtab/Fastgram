#include "CarouselPost.h"
#include "core/Error.h"
#include "core/Reader.h"
#include "core/Writer.h"

void CarouselPost::setContent(const PostDraft& data)
{
    if(data.images.size()<2 || data.images.size()>5)
    {
        throw RuleError("Choose two to five images for a carousel.");
    }
    for(int i=0;i<data.images.size();i++)
    {
        validateImage(data.images[i]);
    }
    images_=data.images;
}

void CarouselPost::writeContent(Writer& out) const
{
    out.number(static_cast<unsigned int>(images_.size()));
    for(int i=0;i<images_.size();i++)
    {
        out.text(images_[i]);
    }
}

void CarouselPost::readContent(Reader& in)
{
    PostDraft data;
    unsigned int count=in.count(5);
    for(unsigned int i=0;i<count;i++)
    {
        data.images.push_back(in.text(150));
    }
    setContent(data);
}
