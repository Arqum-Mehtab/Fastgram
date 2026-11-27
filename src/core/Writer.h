#pragma once
#include <cstdint>
#include <string>
#include <string_view>

namespace ftg {
class Writer {
public:
    void byte(std::uint8_t value);
    void number(std::uint32_t value);
    void wide(std::uint64_t value);
    void flag(bool value) { byte(value ? 1 : 0); }
    void text(std::string_view value);
    void raw(std::string_view value) { bytes_.append(value); }
    const std::string& bytes() const { return bytes_; }
private:
    std::string bytes_;
};
}
