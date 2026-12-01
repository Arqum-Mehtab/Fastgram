#pragma once
#include "core/Serializable.h"
#include <cstddef>

class Likeable {
public:
    Likeable() = default;
    Likeable(const Likeable& other);
    Likeable& operator=(const Likeable& other);
    Likeable(Likeable&& other) noexcept;
    Likeable& operator=(Likeable&& other) noexcept;
    ~Likeable();

    bool liked(Id accountId) const;
    std::size_t likeCount() const {
        return likedCount;
    }
    bool setLike(Id accountId, bool shouldLike);
    void writeLikes(Writer& outputWriter) const;
    void readLikes(Reader& inputReader);
    const Id* likes() const {
        return likedAccountIds;
    }

private:
    Id* likedAccountIds = nullptr;
    std::size_t likedCount = 0;
    std::size_t likedCapacity = 0;

    std::size_t lowerBound(Id accountId) const;
    void ensureCapacity(std::size_t minCapacity);
    void clear();
};
