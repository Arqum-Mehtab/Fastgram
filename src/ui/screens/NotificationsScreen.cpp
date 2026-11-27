#include "NotificationsScreen.h"
#include "ChatScreen.h"
#include "PostDetailScreen.h"
#include "ui/Navigation.h"
#include "ui/Icon.h"

namespace ftg {
NotificationsScreen::NotificationsScreen(UiContext& ui) : ScrollScreen(ui, "Notifications") {}
void NotificationsScreen::render(Page& page, ScreenManager& screens) {
    const auto me = ui_.me();
    const auto unread = ui_.data.notifications.unread(me);
    page.heading("Notifications");
    page.text(std::to_string(unread) + " unread", 16);
    const auto controls = page.row(38, 15);
    if (page.button(Page::part(controls, 0, 2), "Mark all read"))
        ui_.perform([&] { ui_.data.notifications.readAll(me); }, "All notifications marked read.");
    if (page.button(Page::part(controls, 1, 2), "Clear")) {
        auto* context = &ui_;
        ui_.modal.open("Clear notifications?", "The notification history for this account will be removed.",
            [context, me] { context->perform([=] { context->data.notifications.clear(me); }, "Notifications cleared."); });
    }
    const auto requests = ui_.data.users.requests(me);
    if (!requests.empty()) page.heading("Follow requests", 20);
    for (const auto from : requests) {
        const auto* user = ui_.data.users.get(from);
        if (!user) continue;
        if (accountRow(page, *user)) openProfile(ui_, screens, from);
        const auto row = page.row(35);
        if (page.button(Page::part(row, 0, 2), "Accept", true))
            ui_.perform([&] { ui_.data.users.answer(me, from, true); }, "Follow request accepted.");
        if (page.button(Page::part(row, 1, 2), "Decline"))
            ui_.perform([&] { ui_.data.users.answer(me, from, false); }, "Follow request declined.");
    }
    const auto notifications = ui_.data.notifications.list(me);
    if (notifications.empty()) page.text("You're all caught up.");
    for (const auto* value : notifications) {
        const auto& actor = ui_.data.users.require(value->actor());
        const auto row = page.row(72);
        const bool over = page.interactive(row);
        card(row, over || !value->readAlready() ? page.palette.input : page.palette.surface, page.palette.border);
        const Icon icon = [value] {
            switch (value->kind()) {
            case EventKind::Like: return Icon::Heart;
            case EventKind::Comment: case EventKind::Reply: return Icon::Comment;
            case EventKind::Notice: return Icon::Pin;
            case EventKind::Message: return Icon::Send;
            default: return Icon::People;
            }
        }();
        drawIcon(icon, {row.x + 20, row.y + 21}, 21, paint(page.palette.accent));
        const auto description = actor.display() + " " + value->verb();
        paragraph(description, {row.x + 40, row.y + 10, row.width - 62, 39}, 15, page.palette.text);
        label(value->time().label(), {row.x + 40, row.y + 54, row.width - 62, 15}, 12, page.palette.muted);
        if (!value->readAlready()) DrawCircleV({row.x + row.width - 12, row.y + 15}, 3.5f, paint(page.palette.accent));
        if (!over) continue;
        SetMouseCursor(MOUSE_CURSOR_POINTING_HAND);
        if (!IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) continue;
        ui_.perform([&] { ui_.data.notifications.read(me, value->id()); });
        switch (value->destination()) {
        case Destination::Profile: openProfile(ui_, screens, value->actor()); break;
        case Destination::Post: screens.push(std::make_unique<PostDetailScreen>(ui_, value->post())); break;
        case Destination::Chat: screens.push(std::make_unique<ChatScreen>(ui_, value->actor())); break;
        }
    }
}
}
