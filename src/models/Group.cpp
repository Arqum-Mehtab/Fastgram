#include "Group.h"
#include "core/Error.h"
#include "core/Reader.h"
#include "core/TextParser.h"
#include "core/Writer.h"
namespace ftg {
Group::Group(Id id, Id owner, GroupKind kind, std::string_view name)
    : id_(id), owner_(owner), kind_(kind), name_(name) {
    if (!id || !owner || textLength(name_) > 70 || name_.find_first_not_of(" \t\r\n") == std::string::npos)
        throw RuleError("Enter a group name with 1-70 characters.");
    members_.emplace(owner, GroupRole::Owner);
}
GroupRole Group::role(Id user) const {
    const auto found = members_.find(user);
    if (found == members_.end()) throw RuleError("This account is not a group member.");
    return found->second;
}
bool Group::canModerate(Id user) const {
    return contains(user) && role(user) != GroupRole::Member;
}
bool Group::canRemove(Id actor, Id target) const {
    return contains(target) && target != owner_ && (actor == target || actor == owner_ ||
        (canModerate(actor) && role(target) == GroupRole::Member));
}
bool Group::add(Id user) {
    if (!user) throw RuleError("Choose a group member.");
    return members_.emplace(user, GroupRole::Member).second;
}
void Group::role(Id actor, Id target, GroupRole value) {
    if (actor != owner_ || target == owner_ || !contains(target) || value == GroupRole::Owner)
        throw RuleError("Only the owner can change a member's role.");
    members_.at(target) = value;
}
void Group::remove(Id user) {
    if (user == owner_) throw RuleError("The owner can delete the study group.");
    members_.erase(user);
}
void Group::write(Writer& out) const {
    out.number(id_); out.number(owner_); out.text(name_);
    out.number(static_cast<std::uint32_t>(members_.size()));
    for (const auto& member : members_) {
        out.number(member.first);
        out.byte(static_cast<std::uint8_t>(member.second));
    }
}
void Group::read(Reader& in) {
    const auto id = in.number(), owner = in.number();
    *this = Group(id, owner, kind_, in.text(70 * 4));
    const auto count = in.count(200000);
    members_.clear();
    for (std::uint32_t i = 0; i < count; ++i) {
        const auto person = in.number();
        const auto value = in.byte();
        if (!person || value < 1 || value > 3 || (person == owner) != (value == 3) ||
            !members_.emplace(person, static_cast<GroupRole>(value)).second)
            throw DataError("Invalid group membership");
    }
    if (!contains(owner)) throw DataError("Missing group owner");
}
}
