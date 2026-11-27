#pragma once
#include "core/Serializable.h"

namespace ftg {
enum class Relation : std::uint8_t { Follow = 1, Pending, Block, Mute, Restrict };
class Relationship final : public Serializable {
public:
    Relationship() = default;
    Relationship(Id from, Id to, Relation kind) : from_(from), to_(to), kind_(kind) {}
    Id id() const override { return from_; }
    Id from() const { return from_; }
    Id to() const { return to_; }
    Relation kind() const { return kind_; }
    std::uint8_t tag() const override { return static_cast<std::uint8_t>(kind_); }
    void setKind(Relation kind) { kind_ = kind; }
    void write(Writer& out) const override;
    void read(Reader& in) override;
private:
    Id from_ = 0, to_ = 0;
    Relation kind_ = Relation::Follow;
};
}
