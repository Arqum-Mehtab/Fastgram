#pragma once
#include <string>

class Writer
{
public:
    void byte(unsigned char value);
    void number(unsigned int value);
    void wide(unsigned long long value);
    void flag(bool value)
    {
        byte(value ? 1 : 0);
    }
    void text(const std::string& value);
    void raw(const std::string& value)
    {
        bytes_.append(value);
    }
    const std::string& bytes() const
    {
        return bytes_;
    }
private:
    std::string bytes_;
};
