#include "Streak.h"
#include "core/Error.h"
#include "core/Reader.h"
#include "core/Writer.h"
#include <algorithm>

namespace ftg {
void Streak::record(Time time) {
    if (time.seconds() >= 0) days_.insert(static_cast<std::uint32_t>(time.seconds() / 86400));
}
std::size_t Streak::current(Time now) const {
    const auto today = now.seconds() / 86400;
    if (days_.empty() || static_cast<std::int64_t>(*days_.rbegin()) < today - 1) return 0;
    std::size_t length = 1;
    auto i = days_.rbegin(), previous = i++;
    while (i != days_.rend() && *i + 1 == *previous) { ++length; previous = i++; }
    return length;
}
std::size_t Streak::best() const {
    std::size_t largest = 0, run = 0;
    std::uint32_t previous = UINT32_MAX;
    for (const auto day : days_) {
        run = static_cast<std::uint64_t>(previous) + 1 == day ? run + 1 : 1;
        largest = std::max(largest, run);
        previous = day;
    }
    return largest;
}
void Streak::write(Writer& out) const {
    out.number(owner_);
    out.number(static_cast<std::uint32_t>(days_.size()));
    for (const auto day : days_) out.number(day);
}
void Streak::read(Reader& in) {
    owner_ = in.number();
    if (!owner_) throw DataError("Invalid streak owner");
    const auto count = in.count(200000);
    days_.clear();
    for (std::uint32_t i = 0; i < count; ++i) {
        const auto day = in.number();
        if (day > 2932896 || !days_.insert(day).second) throw DataError("Invalid posting day");
    }
}
}
