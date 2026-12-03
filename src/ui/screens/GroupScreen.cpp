#include "GroupScreen.h"
#include "NewPostScreen.h"
#include "ui/Navigation.h"
#include "core/Error.h"

struct RemoveMemberContext
{
    UiContext* ui=nullptr;
    Id me=0;
    Id group=0;
    Id member=0;
};

struct LeaveGroupContext
{
    UiContext* ui=nullptr;
    ScreenManager* screens=nullptr;
    Id me=0;
    Id group=0;
    bool owner=false;
};

static RemoveMemberContext gRemoveMemberCtx;
static LeaveGroupContext gLeaveGroupCtx;

static void onConfirmRemoveMember(void* ctx)
{
    RemoveMemberContext* c=static_cast<RemoveMemberContext*>(ctx);
    c->ui->perform([=]() { c->ui->data.groups.remove(c->me, c->group, c->member); }, "Member removed.");
}

static void onConfirmLeaveGroup(void* ctx)
{
    LeaveGroupContext* c=static_cast<LeaveGroupContext*>(ctx);
    if(c->ui->perform([=]() {
        if(c->owner)
        {
            c->ui->data.eraseGroup(c->me, c->group);
        }
        else
        {
            c->ui->data.groups.remove(c->me, c->group, c->me);
        }
    }, c->owner ? "Group deleted." : "You left the group."))
    {
        c->screens->back();
    }
}

GroupScreen::GroupScreen(UiContext& ui, Id group)
    : ScrollScreen(ui, "Study group"), group_(group)
{
}

void GroupScreen::render(Page& page, ScreenManager& screens)
{
    Id me=ui_.me();
    if(!ui_.data.groups.canRead(me, group_))
    {
        page.text("This private study group is unavailable.");
        return;
    }
    const Group& value=*ui_.data.groups.get(group_);
    page.heading(value.title());
    page.text("Private study group  /  "+std::to_string(value.members().size())+" members");
    Rectangle row=page.row(37);
    if(page.button(Page::part(row, 0, 2), "Group feed", !showMembers_))
    {
        showMembers_=false;
    }
    if(page.button(Page::part(row, 1, 2), "Members", showMembers_))
    {
        showMembers_=true;
    }
    if(showMembers_)
    {
        members(page, screens, value);
        return;
    }
    if(page.button("New group post", true))
    {
        screens.push(new NewPostScreen(ui_, group_));
    }
    DynamicArray<const Post*> posts=ui_.data.posts.groupFeed(me, group_);
    if(posts.empty())
    {
        page.text("There are no group posts yet.");
    }
    for(int i=0;i<posts.size();i++)
    {
        cards_.draw(page, screens, *posts[i]);
    }
}

void GroupScreen::members(Page& page, ScreenManager& screens, const Group& value)
{
    Id me=ui_.me();
    bool owner=value.owner()==me;
    if(value.canModerate(me))
    {
        page.field(invite_, "Add member by username", 24);
        if(page.button("Add member", true) && ui_.perform([&]() {
            const Account* user=ui_.data.users.named(invite_);
            if(user==nullptr)
            {
                throw RuleError("No account matches that username.");
            }
            ui_.data.groups.invite(me, group_, user->id());
        }, "Member added."))
        {
            invite_.clear();
        }
    }
    DynamicArray<GroupMember> snapshot=value.members();
    for(int i=0;i<snapshot.size();i++)
    {
        Id id=snapshot[i].user;
        GroupRole role=snapshot[i].role;
        if(!ui_.data.users.visible(me, id, false))
        {
            continue;
        }
        const Account& member=ui_.data.users.require(id);
        if(accountRow(page, member))
        {
            openProfile(ui_, screens, id);
        }
        page.text(role==GroupRole::Owner ? "Owner" : (role==GroupRole::Moderator ? "Moderator" : "Member"), 14);
        if(id==me || id==value.owner())
        {
            continue;
        }
        bool canRemove=value.canRemove(me, id);
        if(!owner && !canRemove)
        {
            continue;
        }
        Rectangle actions=page.row(35);
        if(owner && page.button(Page::part(actions, 0, 2), role==GroupRole::Moderator ? "Make member" : "Make moderator"))
        {
            ui_.perform([&]() {
                ui_.data.groups.role(me, group_, id, role==GroupRole::Moderator ? GroupRole::Member : GroupRole::Moderator);
            }, "Role updated.");
        }
        if(canRemove && page.button(Page::part(actions, 1, 2), "Remove member"))
        {
            gRemoveMemberCtx.ui=&ui_;
            gRemoveMemberCtx.me=me;
            gRemoveMemberCtx.group=group_;
            gRemoveMemberCtx.member=id;
            ui_.modal.open("Remove member?", "The account will lose access to the private group.",
                onConfirmRemoveMember, &gRemoveMemberCtx);
        }
    }
    if(page.button(owner ? "Delete study group" : "Leave group"))
    {
        gLeaveGroupCtx.ui=&ui_;
        gLeaveGroupCtx.screens=&screens;
        gLeaveGroupCtx.me=me;
        gLeaveGroupCtx.group=group_;
        gLeaveGroupCtx.owner=owner;
        ui_.modal.open(owner ? "Delete study group?" : "Leave study group?",
            owner ? "The group and its feed will be removed permanently." : "You will lose access to the group's feed.",
            onConfirmLeaveGroup, &gLeaveGroupCtx);
    }
}
