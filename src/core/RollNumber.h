#pragma once
#include <string>
#include <string_view>

namespace ftg {
std::string lower(std::string_view value);

class RollNumber {
public:
    explicit RollNumber(std::string_view value);
    const std::string& value() const { return value_; }
    friend bool operator==(const RollNumber& a, const RollNumber& b) { return a.value_ == b.value_; }
private:
    std::string value_;
};
}
