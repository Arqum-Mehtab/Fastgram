#include "Navigation.h"
#include "core/TextParser.h"
#include "ui/screens/ProfileScreen.h"
#include "ui/screens/SocietyScreen.h"
#include "ui/screens/TagScreen.h"
#include "ui/widgets/Avatar.h"

void openProfile(UiContext& ui, ScreenManager& screens, Id id)
{
    if(!ui.data.users.visible(ui.me(), id, false))
    {
        ui.toast.show("This profile is unavailable.");
        return;
    }
    if(ui.data.users.require(id).type()==AccountType::Society)
    {
        screens.push(new SocietyScreen(ui, id));
    }
    else
    {
        screens.push(new ProfileScreen(ui, id));
    }
}

void textLinks(Page& page, ScreenManager& screens, const std::string& value)
{
    DynamicArray<std::string> shown;
    DynamicArray<Link> links;
    DynamicArray<Link> parsed=TextParser::links(value);
    for(int i=0;i<parsed.size();i++)
    {
        std::string key="";
        key+=parsed[i].prefix;
        key+=parsed[i].token;
        if(!shown.contains(key))
        {
            shown.push_back(key);
            links.push_back(parsed[i]);
        }
    }
    for(int i=0;i<links.size();i+=3)
    {
        Rectangle line=page.row(31, 7);
        int count=links.size()-i;
        if(count>3)
        {
            count=3;
        }
        for(int j=0;j<count;j++)
        {
            const Link& link=links[i+j];
            std::string caption="";
            caption+=link.prefix;
            caption+=link.token;
            if(!page.button(Page::part(line, j, 3), caption))
            {
                continue;
            }
            if(link.prefix=='#')
            {
                screens.push(new TagScreen(page.ui, link.token));
            }
            else
            {
                const Account* person=page.ui.data.users.named(link.token);
                if(person!=nullptr)
                {
                    openProfile(page.ui, screens, person->id());
                }
                else
                {
                    page.ui.toast.show("No account matches @"+link.token);
                }
            }
        }
    }
}

bool accountRow(Page& page, const Account& account, bool role)
{
    Rectangle row=page.row(57);
    bool over=page.interactive(row);
    card(row, over ? page.palette.hover : page.palette.surface, page.palette.border);
    Rectangle avRect={row.x+9, row.y+8, 40, 40};
    Avatar(avRect, account.display()).draw();
    if(!account.avatar().empty())
    {
        page.ui.images.draw(ImageFolder::Avatars, account.avatar(), avRect);
    }
    Rectangle nameRect={row.x+60, row.y+8, row.width-82, 20};
    label(account.display(), nameRect, 18, page.palette.text);
    Rectangle subRect={row.x+60, row.y+31, row.width-82, 18};
    label("@"+account.username()+(role ? "  /  "+std::string(account.role()) : ""),
          subRect, 14, page.palette.muted);
    if(over)
    {
        SetMouseCursor(MOUSE_CURSOR_POINTING_HAND);
    }
    return over && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}
