#pragma once
#include "core/Serializable.h"
#include "core/Time.h"
#include <set>

namespace ftg {
class Streak final : public Serializable {
public:
    explicit Streak(Id owner = 0) : owner_(owner) {}
    Id id() const override { return owner_; }
    std::uint8_t tag() const override { return 3; }
    void record(Time time);
    std::size_t current(Time now = Time::now()) const;
    std::size_t best() const;
    void write(Writer& out) const override;
    void read(Reader& in) override;
private:
    Id owner_;
    std::set<std::uint32_t> days_;
};
}
