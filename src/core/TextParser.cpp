#include "TextParser.h"
#include "RollNumber.h"
#include "Error.h"

static bool isWordChar(char c)
{
    return (c>='a' && c<='z') || (c>='A' && c<='Z') || (c>='0' && c<='9') || c=='_';
}

std::size_t textLength(const std::string& text)
{
    std::size_t count=0;
    for(std::size_t i=0;i<text.size();count++)
    {
        unsigned char first=static_cast<unsigned char>(text[i]);
        i++;
        if(first && first<0x80)
        {
            continue;
        }
        unsigned int more=0;
        if(first>=0xc2 && first<=0xdf)
        {
            more=1;
        }
        else if(first>=0xe0 && first<=0xef)
        {
            more=2;
        }
        else if(first>=0xf0 && first<=0xf4)
        {
            more=3;
        }
        if(more==0 || text.size()-i<more)
        {
            throw RuleError("Enter valid UTF-8 text.");
        }
        unsigned int minimum=more==1 ? 0x80 : (more==2 ? 0x800 : 0x10000);
        unsigned int code=first & (0x7fu>>(more+1));
        for(unsigned int n=0;n<more;n++)
        {
            unsigned char next=static_cast<unsigned char>(text[i]);
            i++;
            if((next & 0xc0)!=0x80)
            {
                throw RuleError("Enter valid UTF-8 text.");
            }
            code=(code<<6) | (next & 0x3fu);
        }
        if(code<minimum || code>0x10ffff || (code>=0xd800 && code<=0xdfff))
        {
            throw RuleError("Enter valid UTF-8 text.");
        }
    }
    return count;
}

DynamicArray<Link> TextParser::links(const std::string& text)
{
    DynamicArray<Link> result;
    for(std::size_t i=0;i<text.size();i++)
    {
        char prefix=text[i];
        if((prefix!='#' && prefix!='@') || (i>0 && isWordChar(text[i-1])))
        {
            continue;
        }
        std::size_t end=i+1;
        while(end<text.size() && (isWordChar(text[end]) ||
            (prefix=='@' && text[end]=='.' && end+1<text.size() && isWordChar(text[end+1]))))
        {
            end++;
        }
        if(end==i+1)
        {
            continue;
        }
        Link item;
        item.prefix=prefix;
        item.token=lower(text.substr(i+1, end-i-1));
        item.offset=i;
        item.length=end-i;
        result.push_back(item);
        i=end-1;
    }
    return result;
}
