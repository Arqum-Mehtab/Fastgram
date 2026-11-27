#include "PeopleScreen.h"
#include "services/SearchEngine.h"
#include "ui/Navigation.h"
namespace ftg {
PeopleScreen::PeopleScreen(UiContext& ui, std::string name, std::vector<Id> people)
    : ScrollScreen(ui, std::move(name)), people_(std::move(people)) {}
void PeopleScreen::render(Page& page, ScreenManager& screens) {
    page.heading(title());
    page.field(query_, "Search people", 80);
    const SearchEngine search(ui_.data.users, ui_.data.posts);
    const auto matches = search.people(ui_.me(), query_, &people_);
    if (matches.empty()) page.text("No matching people.");
    for (const auto* person : matches) if (accountRow(page, *person)) openProfile(ui_, screens, person->id());
}
}
