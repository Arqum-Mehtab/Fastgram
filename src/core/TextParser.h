#pragma once
#include <string>
#include <string_view>
#include <vector>

namespace ftg {
std::size_t textLength(std::string_view text);
struct Link { char prefix; std::string token; std::size_t offset, length; };
class TextParser {
public:
    static std::vector<Link> links(std::string_view text);
};
}
