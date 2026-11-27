#include "GroupScreen.h"
#include "NewPostScreen.h"
#include "ui/Navigation.h"
#include "core/Error.h"

namespace ftg {
GroupScreen::GroupScreen(UiContext& ui, Id group) : ScrollScreen(ui, "Study group"), group_(group) {}
void GroupScreen::render(Page& page, ScreenManager& screens) {
    const auto me = ui_.me();
    if (!ui_.data.groups.canRead(me, group_)) { page.text("This private study group is unavailable."); return; }
    const auto& value = *ui_.data.groups.get(group_);
    page.heading(value.title());
    page.text("Private study group  /  " + std::to_string(value.members().size()) + " members");
    const auto row = page.row(37);
    if (page.button(Page::part(row, 0, 2), "Group feed", !showMembers_)) showMembers_ = false;
    if (page.button(Page::part(row, 1, 2), "Members", showMembers_)) showMembers_ = true;
    if (showMembers_) {
        members(page, screens, value);
        return;
    }
    if (page.button("New group post", true)) screens.push(std::make_unique<NewPostScreen>(ui_, group_));
    const auto posts = ui_.data.posts.groupFeed(me, group_);
    if (posts.empty()) page.text("There are no group posts yet.");
    for (const auto* post : posts) cards_.draw(page, screens, *post);
}
void GroupScreen::members(Page& page, ScreenManager& screens, const Group& value) {
    const auto me = ui_.me();
    const bool owner = value.owner() == me;
    if (value.canModerate(me)) {
        page.field(invite_, "Add member by username", 24);
        if (page.button("Add member", true) && ui_.perform([&] {
            const auto* user = ui_.data.users.named(invite_);
            if (!user) throw RuleError("No account matches that username.");
            ui_.data.groups.invite(me, group_, user->id());
        }, "Member added.")) invite_.clear();
    }
    const auto snapshot = value.members();
    for (const auto& [id, role] : snapshot) {
        if (!ui_.data.users.visible(me, id, false)) continue;
        const auto& member = ui_.data.users.require(id);
        if (accountRow(page, member)) openProfile(ui_, screens, id);
        page.text(role == GroupRole::Owner ? "Owner" : role == GroupRole::Moderator ? "Moderator" : "Member", 14);
        if (id == me || id == value.owner()) continue;
        const bool canRemove = value.canRemove(me, id);
        if (!owner && !canRemove) continue;
        const auto actions = page.row(35);
        if (owner && page.button(Page::part(actions, 0, 2), role == GroupRole::Moderator ? "Make member" : "Make moderator"))
            ui_.perform([&] { ui_.data.groups.role(me, group_, id, role == GroupRole::Moderator ? GroupRole::Member : GroupRole::Moderator); }, "Role updated.");
        if (canRemove && page.button(Page::part(actions, 1, 2), "Remove member")) {
            auto* context = &ui_;
            const auto group = group_;
            ui_.modal.open("Remove member?", "The account will lose access to the private group.", [context, me, group, id] {
                context->perform([=] { context->data.groups.remove(me, group, id); }, "Member removed.");
            });
        }
    }
    if (page.button(owner ? "Delete study group" : "Leave group")) {
        auto* context = &ui_;
        const auto group = group_;
        ui_.modal.open(owner ? "Delete study group?" : "Leave study group?",
            owner ? "The group and its feed will be removed permanently." : "You will lose access to the group's feed.",
            [context, &screens, me, group, owner] {
                if (context->perform([=] {
                    if (owner) context->data.eraseGroup(me, group);
                    else context->data.groups.remove(me, group, me);
                }, owner ? "Group deleted." : "You left the group.")) screens.back();
            });
    }
}
}
