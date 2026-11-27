#include "RollNumber.h"
#include "Error.h"
#include <algorithm>
#include <cctype>

namespace ftg {
std::string lower(std::string_view value) {
    std::string result(value);
    for (auto& c : result) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return result;
}
RollNumber::RollNumber(std::string_view value) : value_(lower(value)) {
    if (value_.size() != 8 || value_[0] < 'a' || value_[0] > 'z' || value_[3] != '-')
        throw RuleError("Use a campus roll number such as i26-1234.");
    for (std::size_t i : {1, 2, 4, 5, 6, 7}) {
        if (value_[i] < '0' || value_[i] > '9') throw RuleError("Use a campus roll number such as i26-1234.");
    }
}
}
