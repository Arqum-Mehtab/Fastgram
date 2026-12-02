#include "SettingsScreen.h"
#include "LoginScreen.h"
#include "ScreenManager.h"

struct DeleteAccountContext
{
    UiContext* ui=nullptr;
    ScreenManager* screens=nullptr;
    Id active=0;
};

static DeleteAccountContext gDeleteAccountCtx;

static void onConfirmDeleteAccount(void* ctx)
{
    DeleteAccountContext* c=static_cast<DeleteAccountContext*>(ctx);
    if(c->ui->perform([=]() { c->ui->data.eraseAccount(c->active); }, "Account deleted."))
    {
        c->screens->setActive(false);
    }
}

SettingsScreen::SettingsScreen(UiContext& context)
    : ScrollScreen(context, "Settings")
{
}

void SettingsScreen::render(Page& page, ScreenManager& screens)
{
    page.heading("Settings");
    page.heading("Appearance", 20);
    if(page.toggle("Dark theme", Theme::current().dark()))
    {
        ui_.perform([this]() {
            ui_.data.settings.dark=!Theme::current().dark();
            Theme::current().setDark(ui_.data.settings.dark);
        }, "Theme saved.");
    }
    if(page.button(IsWindowFullscreen() ? "Exit full screen" : "Enter full screen"))
    {
        ToggleFullscreen();
    }
    if(page.toggle("Layout overlay (F1)", ui_.showLayout))
    {
        ui_.showLayout=!ui_.showLayout;
    }
    page.space(12);
    page.heading("Accounts", 20);
    Id active=ui_.me();
    if(page.button("Export profile summary"))
    {
        ui_.perform([&]() { ui_.modal.open("Profile exported", ui_.data.exportProfile(active)); }, "", false);
    }
    const DynamicArray<Id>& openAccounts=ui_.data.session.accounts();
    for(int i=0;i<openAccounts.size();i++)
    {
        Id other=openAccounts[i];
        if(other!=active && page.button("Switch to @"+ui_.data.users.require(other).username()))
        {
            ui_.data.session.switchTo(other);
            screens.setActive(true);
            return;
        }
    }
    if(page.button("Sign in to another account"))
    {
        screens.push(new LoginScreen(ui_, true));
    }
    const DynamicArray<Account*>& allUsers=ui_.data.users.all();
    for(int i=0;i<allUsers.size();i++)
    {
        const Account* user=allUsers[i];
        if(ui_.data.users.has(active, user->id(), Relation::Block) &&
            page.button("Unblock @"+user->username()))
        {
            ui_.perform([&]() { ui_.data.users.toggle(active, user->id(), Relation::Block); }, "Account unblocked.");
        }
    }
    if(page.button("Log out"))
    {
        Event ev;
        ev.kind=EventKind::Activity;
        ev.actor=active;
        ev.action="account.logout";
        ui_.data.events.publish(ev);
        ui_.data.session.close(active);
        screens.setActive(false);
    }
    if(page.button("Delete account"))
    {
        gDeleteAccountCtx.ui=&ui_;
        gDeleteAccountCtx.screens=&screens;
        gDeleteAccountCtx.active=active;
        ui_.modal.open("Delete account?", "Your profile and its associated data will be permanently removed.",
            onConfirmDeleteAccount, &gDeleteAccountCtx);
    }
    if(page.button("About FASTagram"))
    {
        ui_.modal.open("FASTagram", "A local C++17 and raylib app for FAST campus life. "
            "See README.txt and CREDITS.txt for the implementation and asset credits.");
    }
}
