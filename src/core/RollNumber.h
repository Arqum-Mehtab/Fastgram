#pragma once
#include <string>

std::string lower(const std::string& value);

class RollNumber
{
public:
    explicit RollNumber(const std::string& value);
    const std::string& value() const
    {
        return value_;
    }
    friend bool operator==(const RollNumber& a, const RollNumber& b)
    {
        return a.value_==b.value_;
    }
private:
    std::string value_;
};
