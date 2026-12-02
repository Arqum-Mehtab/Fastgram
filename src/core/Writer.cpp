#include "Writer.h"
#include "Error.h"

void Writer::byte(unsigned char value)
{
    bytes_.push_back(static_cast<char>(value));
}

void Writer::number(unsigned int value)
{
    for(unsigned int shift=0;shift<32;shift+=8)
    {
        byte(static_cast<unsigned char>(value>>shift));
    }
}

void Writer::wide(unsigned long long value)
{
    for(unsigned int shift=0;shift<64;shift+=8)
    {
        byte(static_cast<unsigned char>(value>>shift));
    }
}

void Writer::text(const std::string& value)
{
    if(value.size()>1024*1024)
    {
        throw DataError("String exceeds storage limit");
    }
    number(static_cast<unsigned int>(value.size()));
    raw(value);
}
