#pragma once
#include "PostManager.h"
#include "models/Group.h"
#include "models/Streak.h"

namespace ftg {
class GroupManager {
public:
    GroupManager(const UserManager& users, const PostManager& posts, EventBus& events, Id& next);
    Id createStudy(Id owner, std::string_view name);
    void joinSociety(Id user, Id society);
    void leaveSociety(Id user, Id society);
    const Group* society(Id account) const;
    const Group* get(Id id) const;
    bool canRead(Id viewer, Id id) const;
    bool canModerate(Id viewer, Id id) const;
    std::vector<const Group*> studies(Id viewer) const;
    void invite(Id actor, Id group, Id user);
    void role(Id actor, Id group, Id user, GroupRole role);
    void remove(Id actor, Id group, Id user);
    void deleteStudy(Id actor, Id group);
    std::vector<Id> eraseAccount(Id person);
    const Streak& streak(Id user) const;
    std::vector<std::string> badges(Id user) const;
    void load(const FileManager& files);
    void save(const FileManager& files) const;
private:
    Group& require(Id id);
    Id create(Id owner, GroupKind type, std::string_view name);
    void log(Id actor, Id group, const char* action);
    const UserManager& users_;
    const PostManager& posts_;
    EventBus& events_;
    Id& next_;
    std::map<Id, Group> groups_;
    std::map<Id, Streak> streaks_;
};
}
