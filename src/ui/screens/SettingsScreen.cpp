#include "SettingsScreen.h"
#include "LoginScreen.h"
#include "ScreenManager.h"
#include <memory>

namespace ftg {
SettingsScreen::SettingsScreen(UiContext& context) : ScrollScreen(context, "Settings") {}
void SettingsScreen::render(Page& page, ScreenManager& screens) {
    page.heading("Settings");
    page.heading("Appearance", 20);
    if (page.toggle("Dark theme", Theme::current().dark())) {
        ui_.perform([this] {
            ui_.data.settings.dark = !Theme::current().dark();
            Theme::current().setDark(ui_.data.settings.dark);
        }, "Theme saved.");
    }
    if (page.button(IsWindowFullscreen() ? "Exit full screen" : "Enter full screen")) ToggleFullscreen();
    if (page.toggle("Layout overlay (F1)", ui_.showLayout)) ui_.showLayout = !ui_.showLayout;
    page.space(12);
    page.heading("Accounts", 20);
    const Id active = ui_.me();
    if (page.button("Export profile summary"))
        ui_.perform([&] { ui_.modal.open("Profile exported", ui_.data.exportProfile(active)); }, {}, false);
    for (Id other : ui_.data.session.accounts()) {
        if (other != active && page.button("Switch to @" + ui_.data.users.require(other).username())) {
            ui_.data.session.switchTo(other);
            screens.setActive(true);
            return;
        }
    }
    if (page.button("Sign in to another account")) screens.push(std::make_unique<LoginScreen>(ui_, true));
    for (const auto& item : ui_.data.users.all()) {
        if (ui_.data.users.has(active, item.first, Relation::Block) &&
            page.button("Unblock @" + item.second->username())) {
            ui_.perform([&] { ui_.data.users.toggle(active, item.first, Relation::Block); }, "Account unblocked.");
        }
    }
    if (page.button("Log out")) {
        ui_.data.events.publish({EventKind::Activity, active, 0, 0, 0, "account.logout"});
        ui_.data.session.close(active);
        screens.setActive(false);
    }
    if (page.button("Delete account")) {
        auto* context = &ui_;
        ui_.modal.open("Delete account?", "Your profile and its associated data will be permanently removed.",
            [context, active, &screens] {
                if (context->perform([=] { context->data.eraseAccount(active); }, "Account deleted.")) screens.setActive(false);
            });
    }
    if (page.button("About FASTagram")) {
        ui_.modal.open("FASTagram", "A local C++17 and raylib app for FAST campus life. "
            "See README.txt and CREDITS.txt for the implementation and asset credits.");
    }
}
}
