#include "GroupManager.h"
#include "FileManager.h"
#include "core/Error.h"
#include "models/FirstPostBadge.h"
#include "models/StreakBadge.h"
#include <algorithm>

namespace ftg {
GroupManager::GroupManager(const UserManager& users, const PostManager& posts, EventBus& events, Id& next)
    : users_(users), posts_(posts), events_(events), next_(next) {
    events_.listen([this](const Event& event) {
        if (event.action != "post.created") return;
        if (const auto* post = posts_.get(event.post))
            streaks_.try_emplace(event.actor, event.actor).first->second.record(post->time());
    });
}
void GroupManager::log(Id actor, Id group, const char* action) {
    events_.publish({EventKind::Activity, actor, 0, 0, group, action});
}
Id GroupManager::create(Id owner, GroupKind type, std::string_view name) {
    users_.require(owner);
    if (next_ == UINT32_MAX) throw RuleError("No group IDs remain.");
    const auto id = next_;
    groups_.emplace(id, Group(id, owner, type, name));
    ++next_;
    return id;
}
Id GroupManager::createStudy(Id owner, std::string_view name) {
    const auto id = create(owner, GroupKind::Study, name);
    log(owner, id, "study.created");
    return id;
}
const Group* GroupManager::get(Id id) const {
    const auto found = groups_.find(id);
    return found == groups_.end() ? nullptr : &found->second;
}
Group& GroupManager::require(Id id) {
    const auto found = groups_.find(id);
    if (found == groups_.end()) throw RuleError("The group is unavailable.");
    return found->second;
}
const Group* GroupManager::society(Id account) const {
    for (const auto& item : groups_)
        if (item.second.kind() == GroupKind::Society && item.second.owner() == account) return &item.second;
    return nullptr;
}
void GroupManager::joinSociety(Id user, Id account) {
    const auto& owner = users_.require(account);
    if (owner.type() != AccountType::Society || user == account || !users_.visible(user, account, false))
        throw RuleError("This society is unavailable.");
    const auto* current = society(account);
    const auto id = current ? current->id() : create(account, GroupKind::Society, owner.display());
    if (require(id).add(user)) log(user, id, "society.joined");
}
void GroupManager::leaveSociety(Id user, Id account) {
    const auto* current = society(account);
    if (!current || !current->contains(user)) throw RuleError("You are not a member of that society.");
    require(current->id()).remove(user);
    log(user, current->id(), "society.left");
}
bool GroupManager::canRead(Id viewer, Id id) const {
    const auto* group = get(id);
    return group && group->kind() == GroupKind::Study && group->contains(viewer);
}
bool GroupManager::canModerate(Id viewer, Id id) const {
    const auto* group = get(id);
    return canRead(viewer, id) && group->canModerate(viewer);
}
std::vector<const Group*> GroupManager::studies(Id viewer) const {
    std::vector<const Group*> result;
    for (const auto& item : groups_) if (canRead(viewer, item.first)) result.push_back(&item.second);
    return result;
}
void GroupManager::invite(Id actor, Id group, Id user) {
    auto& value = require(group);
    if (value.kind() != GroupKind::Study || !value.canModerate(actor) || !users_.visible(actor, user, false))
        throw RuleError("Only study group owners and moderators can add visible accounts.");
    if (value.add(user)) log(actor, group, "study.member_added");
}
void GroupManager::role(Id actor, Id group, Id user, GroupRole roleValue) {
    require(group).role(actor, user, roleValue);
    log(actor, group, "group.role_changed");
}
void GroupManager::remove(Id actor, Id group, Id user) {
    auto& value = require(group);
    if (!value.canRemove(actor, user)) throw RuleError("You cannot remove this member.");
    value.remove(user);
    log(actor, group, "group.member_removed");
}
void GroupManager::deleteStudy(Id actor, Id group) {
    const auto& value = require(group);
    if (value.kind() != GroupKind::Study || value.owner() != actor) throw RuleError("Only the owner can delete this study group.");
    groups_.erase(group);
    log(actor, group, "study.deleted");
}
std::vector<Id> GroupManager::eraseAccount(Id person) {
    std::vector<Id> removed;
    for (auto it = groups_.begin(); it != groups_.end();) {
        if (it->second.owner() == person) {
            if (it->second.kind() == GroupKind::Study) removed.push_back(it->first);
            it = groups_.erase(it);
        } else { it->second.remove(person); ++it; }
    }
    streaks_.erase(person);
    return removed;
}
const Streak& GroupManager::streak(Id user) const {
    static const Streak empty;
    const auto found = streaks_.find(user);
    return found == streaks_.end() ? empty : found->second;
}
std::vector<std::string> GroupManager::badges(Id user) const {
    const FirstPostBadge first;
    const StreakBadge three;
    const Badge* rules[]{&first, &three};
    std::vector<std::string> names;
    const auto& value = streak(user);
    for (const auto* rule : rules) if (rule->earned(value)) names.emplace_back(rule->name());
    return names;
}
void GroupManager::load(const FileManager& files) {
    decltype(groups_) groups;
    decltype(streaks_) streaks;
    auto next = next_;
    files.readRecords("groups.dat", [&](std::uint8_t tag, Reader& in) {
        if (tag == 3) {
            Streak value;
            value.read(in);
            if (users_.get(value.id()) && !streaks.emplace(value.id(), std::move(value)).second)
                throw DataError("Duplicate posting streak");
            return;
        }
        if (tag != 1 && tag != 2) throw DataError("Unknown group tag");
        Group value(static_cast<GroupKind>(tag));
        value.read(in);
        const auto id = value.id();
        if (id == UINT32_MAX) throw DataError("Invalid group ID");
        next = std::max(next, id + 1);
        if (!users_.get(value.owner())) return;
        std::vector<Id> missing;
        for (const auto& member : value.members()) if (!users_.get(member.first)) missing.push_back(member.first);
        for (const auto person : missing) value.remove(person);
        if (!groups.emplace(id, std::move(value)).second) throw DataError("Duplicate group ID");
    });
    groups_ = std::move(groups);
    streaks_ = std::move(streaks);
    next_ = next;
}
void GroupManager::save(const FileManager& files) const {
    std::vector<const Serializable*> records;
    for (const auto& item : groups_) records.push_back(&item.second);
    for (const auto& item : streaks_) records.push_back(&item.second);
    files.writeRecords("groups.dat", records);
}
}
