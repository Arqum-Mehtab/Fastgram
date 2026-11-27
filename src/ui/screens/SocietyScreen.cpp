#include "SocietyScreen.h"
#include "PeopleScreen.h"
#include "ui/Navigation.h"

namespace ftg {
SocietyScreen::SocietyScreen(UiContext& ui, Id society) : ProfileScreen(ui, society, "Society") {}
void SocietyScreen::extras(Page& page, ScreenManager& screens, Id society) {
    const auto* group = ui_.data.groups.society(society);
    std::vector<Id> members, committee;
    if (group) for (const auto& [person, role] : group->members()) {
        if (person == society || !ui_.data.users.visible(ui_.me(), person, false)) continue;
        members.push_back(person);
        if (role == GroupRole::Moderator) committee.push_back(person);
    }
    page.heading("Society membership", 20);
    const auto me = ui_.me();
    const auto row = page.row(42);
    const bool joined = group && group->contains(me);
    if (me != society && page.button(Page::part(row, 0, 2), joined ? "Leave society" : "Join society", !joined)) {
        ui_.perform([&] {
            if (joined) ui_.data.groups.leaveSociety(me, society);
            else ui_.data.groups.joinSociety(me, society);
        }, joined ? "You left the society." : "You joined the society.");
    }
    if (page.button(Page::part(row, 1, 2), std::to_string(members.size()) + " members"))
        screens.push(std::make_unique<PeopleScreen>(ui_, "Society members", members));
    if (!committee.empty() && page.button("Committee"))
        screens.push(std::make_unique<PeopleScreen>(ui_, "Society committee", committee));
    if (me == society && group) {
        for (const auto person : members) {
            const bool mod = group->role(person) == GroupRole::Moderator;
            if (page.button(std::string(mod ? "Remove committee: @" : "Add to committee: @") + ui_.data.users.require(person).username()))
                ui_.perform([&] { ui_.data.groups.role(me, group->id(), person, mod ? GroupRole::Member : GroupRole::Moderator); }, "Committee updated.");
        }
    }
}
}
