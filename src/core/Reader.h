#pragma once
#include <cstdint>
#include <string>
#include <string_view>

namespace ftg {
class Reader {
public:
    explicit Reader(std::string_view bytes) : bytes_(bytes) {}
    std::uint8_t byte();
    std::uint32_t number();
    std::uint64_t wide();
    bool flag();
    std::uint32_t count(std::uint32_t maximum);
    std::string text(std::uint32_t maximum = 1024 * 1024);
    std::string_view raw(std::size_t length);
    void finish() const;
private:
    std::string_view bytes_;
};
}
