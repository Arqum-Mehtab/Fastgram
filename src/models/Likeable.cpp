#include "Likeable.h"
#include "core/Error.h"
#include "core/Reader.h"
#include "core/Writer.h"
namespace ftg {
bool Likeable::setLike(Id user, bool liked) {
    if (!user) throw RuleError("Sign in to like content.");
    return liked ? likes_.insert(user).second : likes_.erase(user) != 0;
}
void Likeable::writeLikes(Writer& out) const {
    out.number(static_cast<std::uint32_t>(likes_.size()));
    for (const auto user : likes_) out.number(user);
}
void Likeable::readLikes(Reader& in) {
    const auto count = in.count(200000);
    likes_.clear();
    for (std::uint32_t i = 0; i < count; ++i) {
        const auto user = in.number();
        if (!user || !likes_.insert(user).second) throw DataError("Invalid like ID");
    }
}
}
