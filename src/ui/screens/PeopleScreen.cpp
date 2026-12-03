#include "PeopleScreen.h"
#include "services/SearchEngine.h"
#include "ui/Navigation.h"

PeopleScreen::PeopleScreen(UiContext& ui, const std::string& name, const DynamicArray<Id>& people)
    : ScrollScreen(ui, name), people_(people)
{
}

void PeopleScreen::render(Page& page, ScreenManager& screens)
{
    page.heading(title());
    page.field(query_, "Search people", 80);
    SearchEngine search(ui_.data.users, ui_.data.posts);
    DynamicArray<const Account*> matches=search.people(ui_.me(), query_, &people_);
    if(matches.empty())
    {
        page.text("No matching people.");
    }
    for(int i=0;i<matches.size();i++)
    {
        if(accountRow(page, *matches[i]))
        {
            openProfile(ui_, screens, matches[i]->id());
        }
    }
}
