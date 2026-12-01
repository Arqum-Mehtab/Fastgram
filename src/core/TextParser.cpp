#include "TextParser.h"
#include "RollNumber.h"
#include "Error.h"
#include <cctype>
#include <cstdint>

using namespace std;

namespace {

    bool isWordCharacter(char currentChar) {
        return isalnum(static_cast<unsigned char>(currentChar)) != 0 || currentChar == '_';
    }

}

size_t textLength(string_view inputText) {
    size_t codePointCount = 0;
    for (size_t byteIndex = 0; byteIndex < inputText.size(); ++codePointCount) {
        const auto leadingByte = static_cast<unsigned char>(inputText[byteIndex++]);
        if (leadingByte && leadingByte < 0x80) {
            continue;
        }
        const unsigned continuationCount = leadingByte >= 0xc2 && leadingByte <= 0xdf ? 1 :
            leadingByte >= 0xe0 && leadingByte <= 0xef ? 2 :
            leadingByte >= 0xf0 && leadingByte <= 0xf4 ? 3 : 0;
        if (!continuationCount || inputText.size() - byteIndex < continuationCount) {
            throw RuleError("Enter valid UTF-8 text.");
        }
        const uint32_t minimumCodePoint = continuationCount == 1 ? 0x80 :
            continuationCount == 2 ? 0x800 : 0x10000;
        uint32_t decodedCodePoint = leadingByte & (0x7fu >> (continuationCount + 1));
        for (unsigned stepIndex = 0; stepIndex < continuationCount; ++stepIndex) {
            const auto trailingByte = static_cast<unsigned char>(inputText[byteIndex++]);
            if ((trailingByte & 0xc0) != 0x80) {
                throw RuleError("Enter valid UTF-8 text.");
            }
            decodedCodePoint = (decodedCodePoint << 6) | (trailingByte & 0x3fu);
        }
        if (decodedCodePoint < minimumCodePoint || decodedCodePoint > 0x10ffff ||
            (decodedCodePoint >= 0xd800 && decodedCodePoint <= 0xdfff)) {
            throw RuleError("Enter valid UTF-8 text.");
        }
    }
    return codePointCount;
}

LinkList TextParser::links(string_view inputText) {
    LinkList extractedLinks;
    size_t capacity = 0;

    for (size_t charIndex = 0; charIndex < inputText.size(); ++charIndex) {
        const char markerPrefix = inputText[charIndex];
        if ((markerPrefix != '#' && markerPrefix != '@') || (charIndex && isWordCharacter(inputText[charIndex - 1]))) {
            continue;
        }
        size_t tokenEndIndex = charIndex + 1;
        while (tokenEndIndex < inputText.size() && (isWordCharacter(inputText[tokenEndIndex]) ||
            (markerPrefix == '@' && inputText[tokenEndIndex] == '.' &&
                tokenEndIndex + 1 < inputText.size() && isWordCharacter(inputText[tokenEndIndex + 1])))) {
            ++tokenEndIndex;
        }
        if (tokenEndIndex == charIndex + 1) {
            continue;
        }

        if (extractedLinks.count == capacity) {
            size_t newCapacity = capacity == 0 ? 4 : capacity * 2;
            Link* grown = new Link[newCapacity];
            for (size_t i = 0; i < extractedLinks.count; ++i) {
                grown[i] = extractedLinks.items[i];
            }
            delete[] extractedLinks.items;
            extractedLinks.items = grown;
            capacity = newCapacity;
        }

        extractedLinks.items[extractedLinks.count++] = {
            markerPrefix,
            lower(inputText.substr(charIndex + 1, tokenEndIndex - charIndex - 1)),
            charIndex,
            tokenEndIndex - charIndex
        };
        charIndex = tokenEndIndex - 1;
    }
    return extractedLinks;
}