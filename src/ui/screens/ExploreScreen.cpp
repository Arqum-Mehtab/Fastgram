#include "ExploreScreen.h"
#include "TagScreen.h"
#include "services/SearchEngine.h"
#include "ui/Navigation.h"

ExploreScreen::ExploreScreen(UiContext& ui)
    : ScrollScreen(ui, "Explore")
{
}

void ExploreScreen::render(Page& page, ScreenManager& screens)
{
    page.heading("Explore");
    page.field(query_, "Find people, captions or #tags", 100);
    Rectangle modes=page.row(36, 16);
    const char* names[3]={"Posts", "People", "Tags"};
    for(int i=0;i<3;i++)
    {
        if(page.button(Page::part(modes, i, 3), names[i], i==mode_))
        {
            mode_=i;
        }
    }
    SearchEngine search(ui_.data.users, ui_.data.posts);
    if(mode_==1)
    {
        DynamicArray<const Account*> matches=search.people(ui_.me(), query_);
        if(matches.empty())
        {
            page.text("No people match this search.");
        }
        for(int i=0;i<matches.size();i++)
        {
            if(accountRow(page, *matches[i], true))
            {
                openProfile(ui_, screens, matches[i]->id());
            }
        }
        return;
    }
    if(mode_==2)
    {
        DynamicArray<std::string> tags=search.tags(ui_.me(), query_);
        if(tags.empty())
        {
            page.text("No tags match this search.");
        }
        for(int i=0;i<tags.size();i++)
        {
            if(page.button("#"+tags[i]))
            {
                screens.push(new TagScreen(ui_, tags[i]));
            }
        }
        return;
    }
    DynamicArray<const Post*> results=query_.empty() ? ui_.data.posts.explore(ui_.me()) : search.captions(ui_.me(), query_);
    if(results.empty())
    {
        page.text("No posts match this search.");
    }
    float width=Page::part(page.region(0), 0, 3).width;
    for(int i=0;i<results.size();i+=3)
    {
        Rectangle row=page.row(width, 6);
        int count=results.size()-i;
        if(count>3)
        {
            count=3;
        }
        for(int j=0;j<count;j++)
        {
            grid_.tile(page, screens, Page::part(row, j, 3), *results[i+j]);
        }
    }
}
