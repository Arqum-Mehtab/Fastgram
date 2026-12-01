#pragma once
#include <cstdint>
#include <string>
#include <string_view>

using namespace std;

class Writer {
public:
    void byte(uint8_t byteValue);
    void number(uint32_t numberValue);
    void wide(uint64_t wideValue);
    void flag(bool flagValue) {
        byte(flagValue ? 1 : 0);
    }
    void text(string_view textValue);
    void raw(string_view rawSlice) {
        bufferBytes.append(rawSlice);
    }
    const string& bytes() const {
        return bufferBytes;
    }

private:
    string bufferBytes;
};