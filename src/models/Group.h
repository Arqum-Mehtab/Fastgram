#pragma once
#include "core/Serializable.h"
#include <map>

namespace ftg {
enum class GroupKind : std::uint8_t { Society = 1, Study };
enum class GroupRole : std::uint8_t { Member = 1, Moderator, Owner };
class Group final : public Serializable {
public:
    explicit Group(GroupKind kind = GroupKind::Study) : kind_(kind) {}
    Group(Id id, Id owner, GroupKind kind, std::string_view name);
    std::uint8_t tag() const override { return static_cast<std::uint8_t>(kind_); }
    Id id() const override { return id_; }
    Id owner() const { return owner_; }
    GroupKind kind() const { return kind_; }
    const std::string& title() const { return name_; }
    const auto& members() const { return members_; }
    bool contains(Id id) const { return members_.count(id) != 0; }
    GroupRole role(Id user) const;
    bool canModerate(Id user) const;
    bool canRemove(Id actor, Id target) const;
    bool add(Id user);
    void role(Id actor, Id target, GroupRole role);
    void remove(Id user);
    void write(Writer& out) const override;
    void read(Reader& in) override;
private:
    Id id_ = 0, owner_ = 0;
    GroupKind kind_;
    std::string name_;
    std::map<Id, GroupRole> members_;
};
}
