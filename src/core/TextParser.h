#pragma once
#include "DynamicArray.h"
#include <string>

std::size_t textLength(const std::string& text);

struct Link
{
    char prefix;
    std::string token;
    std::size_t offset;
    std::size_t length;
};

class TextParser
{
public:
    static DynamicArray<Link> links(const std::string& text);
};
