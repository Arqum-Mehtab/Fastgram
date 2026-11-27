#include "LoginScreen.h"
#include "SignupScreen.h"
#include "ScreenManager.h"
#include <memory>

namespace ftg {
LoginScreen::LoginScreen(UiContext& context, bool addAccount)
    : ScrollScreen(context, addAccount ? "Add account" : "Sign in"), addAccount_(addAccount) {}
void LoginScreen::render(Page& page, ScreenManager& screens) {
    page.space(addAccount_ ? 12.f : 38.f);
    const auto mark = page.row(56, 23);
    const Rectangle logo{mark.x, mark.y, 56, 56};
    DrawRectangleRounded(logo, .42f, 10, paint(page.palette.accent));
    DrawCircleLines(static_cast<int>(mark.x + 28), static_cast<int>(mark.y + 28), 17, paint(page.palette.onAccent));
    drawText("F", static_cast<int>(mark.x + 20), static_cast<int>(mark.y + 14), 24, paint(page.palette.onAccent));
    page.heading(addAccount_ ? "Add another account" : "FASTagram", 40);
    page.text(addAccount_ ? "Sign in to another account on this computer." : "See what's happening around campus.", 19);
    page.space(22);
    page.field(username_, "Username", 24);
    const bool enter = page.field(password_, "Password", 128, true);
    if (page.button("Sign in", true) || enter) {
        if (ui_.perform([this] { ui_.data.session.open(ui_.data.users.login(username_, password_)); }, {}, false)) {
            screens.setActive(true);
            username_.clear();
            password_.clear();
            ui_.focus = nullptr;
        }
    }
    if (page.button("Create a student account")) screens.push(std::make_unique<SignupScreen>(ui_));
    page.space(9);
    if (ui_.demoAvailable) page.text("Demo sign-in   ayesha  /  campus26", 14);
}
}
