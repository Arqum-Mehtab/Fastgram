#include "Group.h"
#include "core/Error.h"
#include "core/Reader.h"
#include "core/TextParser.h"
#include "core/Writer.h"

Group::Group(Id id, Id owner, GroupKind kind, const std::string& name)
    : id_(id), owner_(owner), kind_(kind), name_(name)
{
    if(id==0 || owner==0 || textLength(name_)>70 || name_.find_first_not_of(" \t\r\n")==std::string::npos)
    {
        throw RuleError("Enter a group name with 1-70 characters.");
    }
    GroupMember member;
    member.user=owner;
    member.role=GroupRole::Owner;
    members_.push_back(member);
}

int Group::findMember(Id user) const
{
    for(int i=0;i<members_.size();i++)
    {
        if(members_[i].user==user)
        {
            return i;
        }
    }
    return -1;
}

bool Group::contains(Id id) const
{
    return findMember(id)!=-1;
}

GroupRole Group::role(Id user) const
{
    int index=findMember(user);
    if(index==-1)
    {
        throw RuleError("This account is not a group member.");
    }
    return members_[index].role;
}

bool Group::canModerate(Id user) const
{
    return contains(user) && role(user)!=GroupRole::Member;
}

bool Group::canRemove(Id actor, Id target) const
{
    return contains(target) && target!=owner_ && (actor==target || actor==owner_ ||
        (canModerate(actor) && role(target)==GroupRole::Member));
}

bool Group::add(Id user)
{
    if(user==0)
    {
        throw RuleError("Choose a group member.");
    }
    if(contains(user))
    {
        return false;
    }
    GroupMember member;
    member.user=user;
    member.role=GroupRole::Member;
    members_.push_back(member);
    return true;
}

void Group::role(Id actor, Id target, GroupRole value)
{
    if(actor!=owner_ || target==owner_ || !contains(target) || value==GroupRole::Owner)
    {
        throw RuleError("Only the owner can change a member's role.");
    }
    int index=findMember(target);
    members_[index].role=value;
}

void Group::remove(Id user)
{
    if(user==owner_)
    {
        throw RuleError("The owner can delete the study group.");
    }
    int index=findMember(user);
    if(index!=-1)
    {
        members_.eraseAt(index);
    }
}

void Group::write(Writer& out) const
{
    out.number(id_);
    out.number(owner_);
    out.text(name_);
    out.number(static_cast<unsigned int>(members_.size()));
    for(int i=0;i<members_.size();i++)
    {
        out.number(members_[i].user);
        out.byte(static_cast<unsigned char>(members_[i].role));
    }
}

void Group::read(Reader& in)
{
    Id id=in.number();
    Id owner=in.number();
    *this=Group(id, owner, kind_, in.text(70*4));
    unsigned int count=in.count(200000);
    members_.clear();
    for(unsigned int i=0;i<count;i++)
    {
        Id person=in.number();
        unsigned char value=in.byte();
        if(person==0 || value<1 || value>3 || (person==owner)!=(value==3) || contains(person))
        {
            throw DataError("Invalid group membership");
        }
        GroupMember member;
        member.user=person;
        member.role=static_cast<GroupRole>(value);
        members_.push_back(member);
    }
    if(!contains(owner))
    {
        throw DataError("Missing group owner");
    }
}
