#include "Writer.h"
#include "Error.h"

namespace ftg {
void Writer::byte(std::uint8_t value) { bytes_.push_back(static_cast<char>(value)); }
void Writer::number(std::uint32_t value) {
    for (unsigned shift = 0; shift < 32; shift += 8) byte(static_cast<std::uint8_t>(value >> shift));
}
void Writer::wide(std::uint64_t value) {
    for (unsigned shift = 0; shift < 64; shift += 8) byte(static_cast<std::uint8_t>(value >> shift));
}
void Writer::text(std::string_view value) {
    if (value.size() > 1024 * 1024) throw DataError("String exceeds storage limit");
    number(static_cast<std::uint32_t>(value.size()));
    raw(value);
}
}
