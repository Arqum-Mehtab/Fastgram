#include "CampusScreen.h"
#include "GroupScreen.h"
#include "NewPostScreen.h"
#include "PostDetailScreen.h"
#include "ui/Navigation.h"

namespace ftg {
CampusScreen::CampusScreen(UiContext& ui) : ScrollScreen(ui, "Campus board") {}
void CampusScreen::render(Page& page, ScreenManager& screens) {
    page.heading("Campus board");
    const char* columns[]{"Notices", "Lost / found", "Study groups"};
    const auto row = page.row(40, 18);
    for (int i = 0; i < 3; ++i)
        if (page.button(Page::part(row, i, 3), columns[i], column_ == i)) column_ = i;
    if (column_ == 2) {
        page.heading("Your study groups", 21);
        const auto studies = ui_.data.groups.studies(ui_.me());
        if (studies.empty()) page.text("You haven't joined a study group yet.");
        for (const auto* group : studies) {
            if (page.button(group->title())) screens.push(std::make_unique<GroupScreen>(ui_, group->id()));
        }
        page.space(10);
        page.field(groupName_, "New private study group", 70);
        if (page.button("Create study group", true)) {
            Id group = 0;
            if (ui_.perform([&] { group = ui_.data.groups.createStudy(ui_.me(), groupName_); }, "Study group created.")) {
                groupName_.clear();
                screens.push(std::make_unique<GroupScreen>(ui_, group));
            }
        }
        page.space(18);
        page.heading("Societies", 22);
        for (const auto& item : ui_.data.users.all()) {
            if (item.second->type() == AccountType::Society && ui_.data.users.visible(ui_.me(), item.first, false) &&
                accountRow(page, *item.second)) openProfile(ui_, screens, item.first);
        }
        return;
    }
    const auto items = ui_.data.posts.campus(ui_.me(), column_ == 0);
    if (items.empty()) page.text(column_ == 0 ? "There are no campus notices yet." : "There are no lost or found items yet.");
    if (column_ == 1 || ui_.data.users.require(ui_.me()).canNotice()) {
        if (page.button(column_ == 0 ? "Create a notice" : "Post a lost or found item", true))
            screens.push(std::make_unique<NewPostScreen>(ui_, 0, column_ == 0 ? PostType::Notice : PostType::LostFound));
    }
    for (const auto* post : items) {
        cards_.draw(page, screens, *post);
        if (post->canClaim(ui_.me()) && page.button("Mark claimed"))
            ui_.perform([&] { ui_.data.posts.claim(ui_.me(), post->id()); }, "Item marked claimed.");
    }
}
}
