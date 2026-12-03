#include "SignupScreen.h"
#include "ScreenManager.h"

SignupScreen::SignupScreen(UiContext& context)
    : ScrollScreen(context, "Create account")
{
}

void SignupScreen::render(Page& page, ScreenManager& screens)
{
    page.heading("Create an account", 34);
    page.text("Use your FAST roll number to register a student account.");
    page.space(10);
    page.field(username_, "Username", 24);
    page.field(display_, "Display name", 48);
    page.field(roll_, "Roll number (i26-1234)", 8);
    bool enter=page.field(password_, "Password (8+ characters)", 128, true);
    if((page.button("Create account", true) || enter) &&
        ui_.perform([this]() { ui_.data.users.create(AccountType::Student, username_, display_, password_, roll_); },
                    "Account created. You can sign in now."))
    {
        screens.back();
    }
}
