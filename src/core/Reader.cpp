#include "Reader.h"
#include "Error.h"

std::string Reader::raw(int length)
{
    int total=static_cast<int>(bytes_.size());
    if(length<0 || length>total-offset_)
    {
        throw DataError("Truncated binary record");
    }
    std::string value=bytes_.substr(static_cast<unsigned int>(offset_), static_cast<unsigned int>(length));
    offset_+=length;
    return value;
}

unsigned char Reader::byte()
{
    if(offset_>=static_cast<int>(bytes_.size()))
    {
        throw DataError("Truncated binary record");
    }
    unsigned char v=static_cast<unsigned char>(bytes_[offset_]);
    offset_++;
    return v;
}

unsigned int Reader::number()
{
    unsigned int result=0;
    for(unsigned int shift=0;shift<32;shift+=8)
    {
        result|=static_cast<unsigned int>(byte())<<shift;
    }
    return result;
}

unsigned long long Reader::wide()
{
    unsigned long long result=0;
    for(unsigned int shift=0;shift<64;shift+=8)
    {
        result|=static_cast<unsigned long long>(byte())<<shift;
    }
    return result;
}

bool Reader::flag()
{
    unsigned char value=byte();
    if(value>1)
    {
        throw DataError("Invalid binary flag");
    }
    return value!=0;
}

unsigned int Reader::count(unsigned int maximum)
{
    unsigned int value=number();
    if(value>maximum)
    {
        throw DataError("Invalid binary length or count");
    }
    return value;
}

std::string Reader::text(unsigned int maximum)
{
    return raw(static_cast<int>(count(maximum)));
}

void Reader::finish() const
{
    if(offset_<static_cast<int>(bytes_.size()))
    {
        throw DataError("Unexpected bytes at end of record");
    }
}
