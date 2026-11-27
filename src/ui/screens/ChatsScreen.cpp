#include "ChatsScreen.h"
#include "ChatScreen.h"
#include "services/SearchEngine.h"
#include "ui/Navigation.h"

namespace ftg {
ChatsScreen::ChatsScreen(UiContext& ui) : ScrollScreen(ui, "Messages") {}
void ChatsScreen::render(Page& page, ScreenManager& screens) {
    page.heading("Messages");
    page.field(query_, "Start a chat by name or username", 80);
    const auto chats = ui_.data.chats.inbox(ui_.me());
    if (query_.empty() && !chats.empty()) {
        page.heading("Recent conversations", 20);
        for (const auto& [peer, conversation] : chats) {
            const auto& user = ui_.data.users.require(peer);
            const auto& latest = conversation->latest();
            const auto unread = conversation->unread(ui_.me());
            const auto r = page.row(61);
            const bool over = page.interactive(r);
            card(r, over ? page.palette.hover : page.palette.surface, page.palette.border);
            label(user.display(), {r.x + 12, r.y + 10, r.width - 108, 24}, 18, page.palette.text);
            label(latest.summary(), {r.x + 12, r.y + 36, r.width - 108, 19}, 15, page.palette.muted);
            label(unread ? std::to_string(unread) + " unread" : latest.time().label(),
                  {r.x + r.width - 92, r.y + 13, 89, 18}, 13, unread ? page.palette.accent : page.palette.muted);
            if (over) {
                SetMouseCursor(MOUSE_CURSOR_POINTING_HAND);
                if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) screens.push(std::make_unique<ChatScreen>(ui_, peer));
            }
        }
    }
    page.heading("Find a person", 20);
    const SearchEngine search(ui_.data.users, ui_.data.posts);
    const auto matches = search.people(ui_.me(), query_);
    for (const auto* user : matches) {
        if (user->id() != ui_.me() && accountRow(page, *user, true))
            screens.push(std::make_unique<ChatScreen>(ui_, user->id()));
    }
}
}
