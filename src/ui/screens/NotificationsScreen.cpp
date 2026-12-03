#include "NotificationsScreen.h"
#include "ChatScreen.h"
#include "PostDetailScreen.h"
#include "ui/Navigation.h"
#include "ui/Icon.h"

struct ClearNotificationsContext
{
    UiContext* ui=nullptr;
    Id me=0;
};

static ClearNotificationsContext gClearNotifCtx;

static void onConfirmClearNotifications(void* ctx)
{
    ClearNotificationsContext* c=static_cast<ClearNotificationsContext*>(ctx);
    c->ui->perform([=]() { c->ui->data.notifications.clear(c->me); }, "Notifications cleared.");
}

static Icon iconForKind(EventKind kind)
{
    switch(kind)
    {
    case EventKind::Like:
        return Icon::Heart;
    case EventKind::Comment:
    case EventKind::Reply:
        return Icon::Comment;
    case EventKind::Notice:
        return Icon::Pin;
    case EventKind::Message:
        return Icon::Send;
    default:
        return Icon::People;
    }
}

NotificationsScreen::NotificationsScreen(UiContext& ui)
    : ScrollScreen(ui, "Notifications")
{
}

void NotificationsScreen::render(Page& page, ScreenManager& screens)
{
    Id me=ui_.me();
    int unread=ui_.data.notifications.unread(me);
    page.heading("Notifications");
    page.text(std::to_string(unread)+" unread", 16);
    Rectangle controls=page.row(38, 15);
    if(page.button(Page::part(controls, 0, 2), "Mark all read"))
    {
        ui_.perform([&]() { ui_.data.notifications.readAll(me); }, "All notifications marked read.");
    }
    if(page.button(Page::part(controls, 1, 2), "Clear"))
    {
        gClearNotifCtx.ui=&ui_;
        gClearNotifCtx.me=me;
        ui_.modal.open("Clear notifications?", "The notification history for this account will be removed.",
            onConfirmClearNotifications, &gClearNotifCtx);
    }
    DynamicArray<Id> requests=ui_.data.users.requests(me);
    if(!requests.empty())
    {
        page.heading("Follow requests", 20);
    }
    for(int i=0;i<requests.size();i++)
    {
        Id from=requests[i];
        const Account* user=ui_.data.users.get(from);
        if(user==nullptr)
        {
            continue;
        }
        if(accountRow(page, *user))
        {
            openProfile(ui_, screens, from);
        }
        Rectangle row=page.row(35);
        if(page.button(Page::part(row, 0, 2), "Accept", true))
        {
            ui_.perform([&]() { ui_.data.users.answer(me, from, true); }, "Follow request accepted.");
        }
        if(page.button(Page::part(row, 1, 2), "Decline"))
        {
            ui_.perform([&]() { ui_.data.users.answer(me, from, false); }, "Follow request declined.");
        }
    }
    DynamicArray<const Notification*> notifications=ui_.data.notifications.list(me);
    if(notifications.empty())
    {
        page.text("You're all caught up.");
    }
    for(int i=0;i<notifications.size();i++)
    {
        const Notification* value=notifications[i];
        const Account& actor=ui_.data.users.require(value->actor());
        Rectangle row=page.row(72);
        bool over=page.interactive(row);
        card(row, (over || !value->readAlready()) ? page.palette.input : page.palette.surface, page.palette.border);
        Icon icon=iconForKind(value->kind());
        Vector2 iconPos={row.x+20, row.y+21};
        drawIcon(icon, iconPos, 21, paint(page.palette.accent));
        std::string description=actor.display()+" "+value->verb();
        Rectangle descRect={row.x+40, row.y+10, row.width-62, 39};
        paragraph(description, descRect, 15, page.palette.text);
        Rectangle timeRect={row.x+40, row.y+54, row.width-62, 15};
        label(value->time().label(), timeRect, 12, page.palette.muted);
        if(!value->readAlready())
        {
            Vector2 dotPos={row.x+row.width-12, row.y+15};
            DrawCircleV(dotPos, 3.5f, paint(page.palette.accent));
        }
        if(!over)
        {
            continue;
        }
        SetMouseCursor(MOUSE_CURSOR_POINTING_HAND);
        if(!IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
        {
            continue;
        }
        ui_.perform([&]() { ui_.data.notifications.read(me, value->id()); });
        switch(value->destination())
        {
        case Destination::Profile:
            openProfile(ui_, screens, value->actor());
            break;
        case Destination::Post:
            screens.push(new PostDetailScreen(ui_, value->post()));
            break;
        case Destination::Chat:
            screens.push(new ChatScreen(ui_, value->actor()));
            break;
        }
    }
}
