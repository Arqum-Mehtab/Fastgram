#include "SocietyScreen.h"
#include "PeopleScreen.h"
#include "ui/Navigation.h"

SocietyScreen::SocietyScreen(UiContext& ui, Id society)
    : ProfileScreen(ui, society, "Society")
{
}

void SocietyScreen::extras(Page& page, ScreenManager& screens, Id society)
{
    const Group* group=ui_.data.groups.society(society);
    DynamicArray<Id> members;
    DynamicArray<Id> committee;
    if(group!=nullptr)
    {
        const DynamicArray<GroupMember>& groupMembers=group->members();
        for(int i=0;i<groupMembers.size();i++)
        {
            Id person=groupMembers[i].user;
            GroupRole role=groupMembers[i].role;
            if(person==society || !ui_.data.users.visible(ui_.me(), person, false))
            {
                continue;
            }
            members.push_back(person);
            if(role==GroupRole::Moderator)
            {
                committee.push_back(person);
            }
        }
    }
    page.heading("Society membership", 20);
    Id me=ui_.me();
    Rectangle row=page.row(42);
    bool joined=group!=nullptr && group->contains(me);
    if(me!=society && page.button(Page::part(row, 0, 2), joined ? "Leave society" : "Join society", !joined))
    {
        ui_.perform([&]() {
            if(joined)
            {
                ui_.data.groups.leaveSociety(me, society);
            }
            else
            {
                ui_.data.groups.joinSociety(me, society);
            }
        }, joined ? "You left the society." : "You joined the society.");
    }
    if(page.button(Page::part(row, 1, 2), std::to_string(members.size())+" members"))
    {
        screens.push(new PeopleScreen(ui_, "Society members", members));
    }
    if(!committee.empty() && page.button("Committee"))
    {
        screens.push(new PeopleScreen(ui_, "Society committee", committee));
    }
    if(me==society && group!=nullptr)
    {
        for(int i=0;i<members.size();i++)
        {
            Id person=members[i];
            bool mod=group->role(person)==GroupRole::Moderator;
            std::string btnText=std::string(mod ? "Remove committee: @" : "Add to committee: @")+ui_.data.users.require(person).username();
            if(page.button(btnText))
            {
                ui_.perform([&]() {
                    ui_.data.groups.role(me, group->id(), person, mod ? GroupRole::Member : GroupRole::Moderator);
                }, "Committee updated.");
            }
        }
    }
}
