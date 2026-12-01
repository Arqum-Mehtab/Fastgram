#include "Reader.h"
#include "Error.h"

std::string_view Reader::raw(std::size_t length) {
    if (length > remainingBytes.size()) throw DataError("Truncated binary record");
    const auto value = remainingBytes.substr(0, length);
    remainingBytes.remove_prefix(length);
    return value;
}
std::uint8_t Reader::byte() { return static_cast<std::uint8_t>(raw(1)[0]); }
std::uint32_t Reader::number() {
    std::uint32_t result = 0;
    for (unsigned shift = 0; shift < 32; shift += 8) result |= static_cast<std::uint32_t>(byte()) << shift;
    return result;
}
std::uint64_t Reader::wide() {
    std::uint64_t result = 0;
    for (unsigned shift = 0; shift < 64; shift += 8) result |= static_cast<std::uint64_t>(byte()) << shift;
    return result;
}
bool Reader::flag() {
    const auto value = byte();
    if (value > 1) throw DataError("Invalid binary flag");
    return value != 0;
}
std::uint32_t Reader::count(std::uint32_t maximum) {
    const auto value = number();
    if (value > maximum) throw DataError("Invalid binary length or count");
    return value;
}
std::string Reader::text(std::uint32_t maximum) { return std::string(raw(count(maximum))); }
void Reader::finish() const { if (!remainingBytes.empty()) throw DataError("Unexpected bytes at end of record"); }

