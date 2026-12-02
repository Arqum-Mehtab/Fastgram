#include "HomeScreen.h"
#include "CampusScreen.h"
#include "ScreenManager.h"

HomeScreen::HomeScreen(UiContext& context)
    : ScrollScreen(context, "Home")
{
}

void HomeScreen::render(Page& page, ScreenManager& screens)
{
    page.heading("Home");
    Rectangle modes=page.row(36, 15);
    const char* names[3]={"Newest", "Most liked", "Following"};
    for(int i=0;i<3;i++)
    {
        FeedSort mode=static_cast<FeedSort>(i);
        if(page.button(Page::part(modes, i, 3), names[i], sort_==mode))
        {
            sort_=mode;
        }
    }
    DynamicArray<const Post*> posts=ui_.data.posts.home(ui_.me(), sort_);
    bool notice=!posts.empty() && posts.front()->pinned();
    if(notice)
    {
        for(int i=0;i<posts.size();i++)
        {
            const Post* item=posts[i];
            if(!item->pinned())
            {
                break;
            }
            Rectangle panel=page.row(94, 15);
            bool over=page.interactive(panel);
            card(panel, over ? page.palette.hover : page.palette.input, page.palette.border);
            Rectangle titleRect={panel.x+13, panel.y+13, panel.width-26, 18};
            label("PINNED NOTICE   /   CAMPUS BOARD", titleRect, 14, page.palette.accent);
            Rectangle bodyRect={panel.x+13, panel.y+37, panel.width-26, 49};
            paragraph(item->caption(), bodyRect, 16, page.palette.text);
            if(over)
            {
                SetMouseCursor(MOUSE_CURSOR_POINTING_HAND);
                if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
                {
                    screens.push(new CampusScreen(ui_));
                }
            }
        }
    }
    else if(page.button("Open campus board"))
    {
        screens.push(new CampusScreen(ui_));
    }
    bool any=false;
    for(int i=0;i<posts.size();i++)
    {
        const Post* post=posts[i];
        if(post->pinned())
        {
            continue;
        }
        cards_.draw(page, screens, *post);
        any=true;
    }
    if(!any)
    {
        page.space(7);
        page.heading("Your feed is quiet", 21);
        page.text("Follow people on campus to see their posts here.");
        if(page.button("Explore campus", true))
        {
            screens.select(Tab::Explore);
        }
    }
}
