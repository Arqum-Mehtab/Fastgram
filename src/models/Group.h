#pragma once
#include "core/DynamicArray.h"
#include "core/Serializable.h"
#include <string>

enum class GroupKind : unsigned char
{
    Society=1,
    Study
};

enum class GroupRole : unsigned char
{
    Member=1,
    Moderator,
    Owner
};

struct GroupMember
{
    Id user=0;
    GroupRole role=GroupRole::Member;
};

class Group final : public Serializable
{
public:
    explicit Group(GroupKind kind=GroupKind::Study) : kind_(kind) {}
    Group(Id id, Id owner, GroupKind kind, const std::string& name);
    unsigned char tag() const override
    {
        return static_cast<unsigned char>(kind_);
    }
    Id id() const override
    {
        return id_;
    }
    Id owner() const
    {
        return owner_;
    }
    GroupKind kind() const
    {
        return kind_;
    }
    const std::string& title() const
    {
        return name_;
    }
    const DynamicArray<GroupMember>& members() const
    {
        return members_;
    }
    bool contains(Id id) const;
    GroupRole role(Id user) const;
    bool canModerate(Id user) const;
    bool canRemove(Id actor, Id target) const;
    bool add(Id user);
    void role(Id actor, Id target, GroupRole role);
    void remove(Id user);
    void write(Writer& out) const override;
    void read(Reader& in) override;
private:
    int findMember(Id user) const;
    Id id_=0;
    Id owner_=0;
    GroupKind kind_;
    std::string name_;
    DynamicArray<GroupMember> members_;
};
