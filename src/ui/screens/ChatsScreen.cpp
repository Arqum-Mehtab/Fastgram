#include "ChatsScreen.h"
#include "ChatScreen.h"
#include "services/SearchEngine.h"
#include "ui/Navigation.h"

ChatsScreen::ChatsScreen(UiContext& ui)
    : ScrollScreen(ui, "Messages")
{
}

void ChatsScreen::render(Page& page, ScreenManager& screens)
{
    page.heading("Messages");
    page.field(query_, "Start a chat by name or username", 80);
    DynamicArray<InboxEntry> chats=ui_.data.chats.inbox(ui_.me());
    if(query_.empty() && !chats.empty())
    {
        page.heading("Recent conversations", 20);
        for(int i=0;i<chats.size();i++)
        {
            Id peer=chats[i].peer;
            const Conversation* conversation=chats[i].conversation;
            const Account& user=ui_.data.users.require(peer);
            const Message& latest=conversation->latest();
            int unread=conversation->unread(ui_.me());
            Rectangle r=page.row(61);
            bool over=page.interactive(r);
            card(r, over ? page.palette.hover : page.palette.surface, page.palette.border);
            Rectangle nameRect={r.x+12, r.y+10, r.width-108, 24};
            label(user.display(), nameRect, 18, page.palette.text);
            Rectangle sumRect={r.x+12, r.y+36, r.width-108, 19};
            label(latest.summary(), sumRect, 15, page.palette.muted);
            Rectangle timeRect={r.x+r.width-92, r.y+13, 89, 18};
            label(unread!=0 ? std::to_string(unread)+" unread" : latest.time().label(),
                  timeRect, 13, unread!=0 ? page.palette.accent : page.palette.muted);
            if(over)
            {
                SetMouseCursor(MOUSE_CURSOR_POINTING_HAND);
                if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
                {
                    screens.push(new ChatScreen(ui_, peer));
                }
            }
        }
    }
    page.heading("Find a person", 20);
    SearchEngine search(ui_.data.users, ui_.data.posts);
    DynamicArray<const Account*> matches=search.people(ui_.me(), query_);
    for(int i=0;i<matches.size();i++)
    {
        const Account* user=matches[i];
        if(user->id()!=ui_.me() && accountRow(page, *user, true))
        {
            screens.push(new ChatScreen(ui_, user->id()));
        }
    }
}
