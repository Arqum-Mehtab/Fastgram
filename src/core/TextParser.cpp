#include "TextParser.h"
#include "RollNumber.h"
#include "Error.h"
#include <cctype>
#include <cstdint>

namespace ftg {
namespace {
bool word(char c) { return std::isalnum(static_cast<unsigned char>(c)) != 0 || c == '_'; }
}
std::size_t textLength(std::string_view text) {
    std::size_t count = 0;
    for (std::size_t i = 0; i < text.size(); ++count) {
        const auto first = static_cast<unsigned char>(text[i++]);
        if (first && first < 0x80) continue;
        const unsigned more = first >= 0xc2 && first <= 0xdf ? 1 :
            first >= 0xe0 && first <= 0xef ? 2 : first >= 0xf0 && first <= 0xf4 ? 3 : 0;
        if (!more || text.size() - i < more) throw RuleError("Enter valid UTF-8 text.");
        const std::uint32_t minimum = more == 1 ? 0x80 : more == 2 ? 0x800 : 0x10000;
        std::uint32_t code = first & (0x7fu >> (more + 1));
        for (unsigned n = 0; n < more; ++n) {
            const auto next = static_cast<unsigned char>(text[i++]);
            if ((next & 0xc0) != 0x80) throw RuleError("Enter valid UTF-8 text.");
            code = (code << 6) | (next & 0x3fu);
        }
        if (code < minimum || code > 0x10ffff || (code >= 0xd800 && code <= 0xdfff))
            throw RuleError("Enter valid UTF-8 text.");
    }
    return count;
}
std::vector<Link> TextParser::links(std::string_view text) {
    std::vector<Link> result;
    for (std::size_t i = 0; i < text.size(); ++i) {
        const auto prefix = text[i];
        if ((prefix != '#' && prefix != '@') || (i && word(text[i - 1]))) continue;
        std::size_t end = i + 1;
        while (end < text.size() && (word(text[end]) ||
            (prefix == '@' && text[end] == '.' && end + 1 < text.size() && word(text[end + 1])))) ++end;
        if (end == i + 1) continue;
        result.push_back({prefix, lower(text.substr(i + 1, end - i - 1)), i, end - i});
        i = end - 1;
    }
    return result;
}
}
