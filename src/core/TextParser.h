#pragma once
#include <cstddef>
#include <string>
#include <string_view>

using namespace std;

size_t textLength(string_view inputText);

struct Link {
    char prefix = '\0';
    string token;
    size_t offset = 0;
    size_t length = 0;
};

struct LinkList {
    Link* items = nullptr;
    size_t count = 0;

    LinkList() = default;

    LinkList(const LinkList& other) {
        if (other.count > 0 && other.items != nullptr) {
            items = new Link[other.count];
            count = other.count;
            for (size_t i = 0; i < count; ++i) {
                items[i] = other.items[i];
            }
        }
    }

    LinkList& operator=(const LinkList& other) {
        if (this == &other) {
            return *this;
        }
        Link* copied = nullptr;
        if (other.count > 0 && other.items != nullptr) {
            copied = new Link[other.count];
            for (size_t i = 0; i < other.count; ++i) {
                copied[i] = other.items[i];
            }
        }
        delete[] items;
        items = copied;
        count = other.count;
        return *this;
    }

    LinkList(LinkList&& other) noexcept
        : items(other.items), count(other.count) {
        other.items = nullptr;
        other.count = 0;
    }

    LinkList& operator=(LinkList&& other) noexcept {
        if (this == &other) {
            return *this;
        }
        delete[] items;
        items = other.items;
        count = other.count;
        other.items = nullptr;
        other.count = 0;
        return *this;
    }

    ~LinkList() {
        delete[] items;
    }

    size_t size() const {
        return count;
    }
    bool empty() const {
        return count == 0;
    }
    const Link& operator[](size_t index) const {
        return items[index];
    }
    Link& operator[](size_t index) {
        return items[index];
    }
    const Link* begin() const {
        return items;
    }
    const Link* end() const {
        return items + count;
    }
    Link* begin() {
        return items;
    }
    Link* end() {
        return items + count;
    }
};

class TextParser {
public:
    static LinkList links(string_view inputText);
};