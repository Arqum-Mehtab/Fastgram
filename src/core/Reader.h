#pragma once
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>

using namespace std;

class Reader {
public:
    explicit Reader(string_view inputBytes) : remainingBytes(inputBytes) {}

    uint8_t byte();
    uint32_t number();
    uint64_t wide();
    bool flag();
    uint32_t count(uint32_t maxAllowedCount);
    string text(uint32_t maxAllowedLength = 1024 * 1024);
    string_view raw(size_t byteLength);
    void finish() const;

private:
    string_view remainingBytes;
};