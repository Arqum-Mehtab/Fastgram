#include "PhotoPost.h"
#include "core/Error.h"
#include "core/Reader.h"
#include "core/Writer.h"

void PhotoPost::setContent(const PostDraft& data)
{
    if(data.images.size()!=1)
    {
        throw RuleError("Choose one image for a photo post.");
    }
    for(int i=0;i<data.images.size();i++)
    {
        validateImage(data.images[i]);
    }
    images_=data.images;
}

void PhotoPost::writeContent(Writer& out) const
{
    out.number(static_cast<unsigned int>(images_.size()));
    for(int i=0;i<images_.size();i++)
    {
        out.text(images_[i]);
    }
}

void PhotoPost::readContent(Reader& in)
{
    PostDraft data;
    unsigned int count=in.count(1);
    for(unsigned int i=0;i<count;i++)
    {
        data.images.push_back(in.text(150));
    }
    setContent(data);
}
