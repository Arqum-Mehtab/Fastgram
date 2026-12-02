#pragma once
#include "PostManager.h"
#include "core/DynamicArray.h"
#include "models/Group.h"
#include "models/Streak.h"
#include <string>

class GroupManager : public EventListener
{
public:
    GroupManager(const UserManager& users, const PostManager& posts, EventBus& events, Id& next);
    void onEvent(const Event& event) override;
    Id createStudy(Id owner, const std::string& name);
    void joinSociety(Id user, Id society);
    void leaveSociety(Id user, Id society);
    const Group* society(Id account) const;
    const Group* get(Id id) const;
    bool canRead(Id viewer, Id id) const;
    bool canModerate(Id viewer, Id id) const;
    DynamicArray<const Group*> studies(Id viewer) const;
    void invite(Id actor, Id group, Id user);
    void role(Id actor, Id group, Id user, GroupRole role);
    void remove(Id actor, Id group, Id user);
    void deleteStudy(Id actor, Id group);
    DynamicArray<Id> eraseAccount(Id person);
    const Streak& streak(Id user) const;
    DynamicArray<std::string> badges(Id user) const;
    void load(const FileManager& files);
    void save(const FileManager& files) const;
private:
    Group& require(Id id);
    int findGroupIndex(Id id) const;
    int findStreakIndex(Id user) const;
    Id create(Id owner, GroupKind type, const std::string& name);
    void log(Id actor, Id group, const char* action);
    const UserManager& users_;
    const PostManager& posts_;
    EventBus& events_;
    Id& next_;
    DynamicArray<Group> groups_;
    DynamicArray<Streak> streaks_;
};
