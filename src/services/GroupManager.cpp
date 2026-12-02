#include "GroupManager.h"
#include "FileManager.h"
#include "core/Error.h"
#include "models/FirstPostBadge.h"
#include "models/StreakBadge.h"

struct GroupLoadState
{
    const UserManager* users=nullptr;
    DynamicArray<Group> groups;
    DynamicArray<Streak> streaks;
    Id next=1;
};

static void decodeGroupRecord(unsigned char tag, Reader& in, void* context)
{
    GroupLoadState* state=static_cast<GroupLoadState*>(context);
    if(tag==3)
    {
        Streak value;
        value.read(in);
        if(state->users->get(value.id())!=nullptr)
        {
            for(int i=0;i<state->streaks.size();i++)
            {
                if(state->streaks[i].id()==value.id())
                {
                    throw DataError("Duplicate posting streak");
                }
            }
            state->streaks.push_back(value);
        }
        return;
    }
    if(tag!=1 && tag!=2)
    {
        throw DataError("Unknown group tag");
    }
    Group value(static_cast<GroupKind>(tag));
    value.read(in);
    Id id=value.id();
    if(id==0xffffffffu)
    {
        throw DataError("Invalid group ID");
    }
    if(id+1>state->next)
    {
        state->next=id+1;
    }
    if(state->users->get(value.owner())==nullptr)
    {
        return;
    }
    DynamicArray<Id> missing;
    const DynamicArray<GroupMember>& members=value.members();
    for(int i=0;i<members.size();i++)
    {
        if(state->users->get(members[i].user)==nullptr)
        {
            missing.push_back(members[i].user);
        }
    }
    for(int i=0;i<missing.size();i++)
    {
        value.remove(missing[i]);
    }
    for(int i=0;i<state->groups.size();i++)
    {
        if(state->groups[i].id()==id)
        {
            throw DataError("Duplicate group ID");
        }
    }
    state->groups.push_back(value);
}

GroupManager::GroupManager(const UserManager& users, const PostManager& posts, EventBus& events, Id& next)
    : users_(users), posts_(posts), events_(events), next_(next)
{
    events_.listen(this);
}

void GroupManager::onEvent(const Event& event)
{
    if(event.action!="post.created")
    {
        return;
    }
    const Post* post=posts_.get(event.post);
    if(post==nullptr)
    {
        return;
    }
    int idx=findStreakIndex(event.actor);
    if(idx==-1)
    {
        streaks_.push_back(Streak(event.actor));
        idx=streaks_.size()-1;
    }
    streaks_[idx].record(post->time());
}

int GroupManager::findGroupIndex(Id id) const
{
    for(int i=0;i<groups_.size();i++)
    {
        if(groups_[i].id()==id)
        {
            return i;
        }
    }
    return -1;
}

int GroupManager::findStreakIndex(Id user) const
{
    for(int i=0;i<streaks_.size();i++)
    {
        if(streaks_[i].id()==user)
        {
            return i;
        }
    }
    return -1;
}

void GroupManager::log(Id actor, Id group, const char* action)
{
    Event ev;
    ev.kind=EventKind::Activity;
    ev.actor=actor;
    ev.subject=group;
    ev.action=action;
    events_.publish(ev);
}

Id GroupManager::create(Id owner, GroupKind type, const std::string& name)
{
    users_.require(owner);
    if(next_==0xffffffffu)
    {
        throw RuleError("No group IDs remain.");
    }
    Id id=next_;
    groups_.push_back(Group(id, owner, type, name));
    next_++;
    return id;
}

Id GroupManager::createStudy(Id owner, const std::string& name)
{
    Id id=create(owner, GroupKind::Study, name);
    log(owner, id, "study.created");
    return id;
}

const Group* GroupManager::get(Id id) const
{
    int idx=findGroupIndex(id);
    return idx==-1 ? nullptr : &groups_[idx];
}

Group& GroupManager::require(Id id)
{
    int idx=findGroupIndex(id);
    if(idx==-1)
    {
        throw RuleError("The group is unavailable.");
    }
    return groups_[idx];
}

const Group* GroupManager::society(Id account) const
{
    for(int i=0;i<groups_.size();i++)
    {
        if(groups_[i].kind()==GroupKind::Society && groups_[i].owner()==account)
        {
            return &groups_[i];
        }
    }
    return nullptr;
}

void GroupManager::joinSociety(Id user, Id account)
{
    const Account& owner=users_.require(account);
    if(owner.type()!=AccountType::Society || user==account || !users_.visible(user, account, false))
    {
        throw RuleError("This society is unavailable.");
    }
    const Group* current=society(account);
    Id id=current!=nullptr ? current->id() : create(account, GroupKind::Society, owner.display());
    if(require(id).add(user))
    {
        log(user, id, "society.joined");
    }
}

void GroupManager::leaveSociety(Id user, Id account)
{
    const Group* current=society(account);
    if(current==nullptr || !current->contains(user))
    {
        throw RuleError("You are not a member of that society.");
    }
    require(current->id()).remove(user);
    log(user, current->id(), "society.left");
}

bool GroupManager::canRead(Id viewer, Id id) const
{
    const Group* group=get(id);
    return group!=nullptr && group->kind()==GroupKind::Study && group->contains(viewer);
}

bool GroupManager::canModerate(Id viewer, Id id) const
{
    const Group* group=get(id);
    return canRead(viewer, id) && group->canModerate(viewer);
}

DynamicArray<const Group*> GroupManager::studies(Id viewer) const
{
    DynamicArray<const Group*> result;
    for(int i=0;i<groups_.size();i++)
    {
        if(canRead(viewer, groups_[i].id()))
        {
            result.push_back(&groups_[i]);
        }
    }
    return result;
}

void GroupManager::invite(Id actor, Id group, Id user)
{
    Group& value=require(group);
    if(value.kind()!=GroupKind::Study || !value.canModerate(actor) || !users_.visible(actor, user, false))
    {
        throw RuleError("Only study group owners and moderators can add visible accounts.");
    }
    if(value.add(user))
    {
        log(actor, group, "study.member_added");
    }
}

void GroupManager::role(Id actor, Id group, Id user, GroupRole roleValue)
{
    require(group).role(actor, user, roleValue);
    log(actor, group, "group.role_changed");
}

void GroupManager::remove(Id actor, Id group, Id user)
{
    Group& value=require(group);
    if(!value.canRemove(actor, user))
    {
        throw RuleError("You cannot remove this member.");
    }
    value.remove(user);
    log(actor, group, "group.member_removed");
}

void GroupManager::deleteStudy(Id actor, Id group)
{
    const Group& value=require(group);
    if(value.kind()!=GroupKind::Study || value.owner()!=actor)
    {
        throw RuleError("Only the owner can delete this study group.");
    }
    int idx=findGroupIndex(group);
    if(idx!=-1)
    {
        groups_.eraseAt(idx);
    }
    log(actor, group, "study.deleted");
}

DynamicArray<Id> GroupManager::eraseAccount(Id person)
{
    DynamicArray<Id> removed;
    for(int i=groups_.size()-1;i>=0;i--)
    {
        if(groups_[i].owner()==person)
        {
            if(groups_[i].kind()==GroupKind::Study)
            {
                removed.push_back(groups_[i].id());
            }
            groups_.eraseAt(i);
        }
        else
        {
            groups_[i].remove(person);
        }
    }
    int streakIdx=findStreakIndex(person);
    if(streakIdx!=-1)
    {
        streaks_.eraseAt(streakIdx);
    }
    return removed;
}

const Streak& GroupManager::streak(Id user) const
{
    static const Streak empty;
    int idx=findStreakIndex(user);
    return idx==-1 ? empty : streaks_[idx];
}

DynamicArray<std::string> GroupManager::badges(Id user) const
{
    FirstPostBadge first;
    StreakBadge three;
    const Badge* rules[2]={&first, &three};
    DynamicArray<std::string> names;
    const Streak& value=streak(user);
    for(int i=0;i<2;i++)
    {
        if(rules[i]->earned(value))
        {
            names.push_back(rules[i]->name());
        }
    }
    return names;
}

void GroupManager::load(const FileManager& files)
{
    GroupLoadState state;
    state.users=&users_;
    state.next=next_;
    files.readRecords("groups.dat", decodeGroupRecord, &state);
    groups_=state.groups;
    streaks_=state.streaks;
    next_=state.next;
}

void GroupManager::save(const FileManager& files) const
{
    DynamicArray<const Serializable*> records;
    for(int i=0;i<groups_.size();i++)
    {
        records.push_back(&groups_[i]);
    }
    for(int i=0;i<streaks_.size();i++)
    {
        records.push_back(&streaks_[i]);
    }
    files.writeRecords("groups.dat", records);
}
