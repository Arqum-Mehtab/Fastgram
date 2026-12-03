#include "LoginScreen.h"
#include "SignupScreen.h"
#include "ScreenManager.h"

LoginScreen::LoginScreen(UiContext& context, bool addAccount)
    : ScrollScreen(context, addAccount ? "Add account" : "Sign in"), addAccount_(addAccount)
{
}

static void drawCenteredText(const std::string& text, Rectangle row, int size, Color color)
{
    int w=textWidth(text.c_str(), size);
    int x=static_cast<int>(row.x+(row.width-static_cast<float>(w))/2.f);
    int y=static_cast<int>(row.y+(row.height-static_cast<float>(size))/2.f);
    drawText(text.c_str(), x, y, size, color);
}

static void drawSparkle(float cx, float cy, float r, Color color)
{
    DrawLineEx({cx-r, cy}, {cx+r, cy}, 1.5f, color);
    DrawLineEx({cx, cy-r}, {cx, cy+r}, 1.5f, color);
    DrawCircleV({cx, cy}, r*0.28f, color);
}

static void drawCornerAccents(Rectangle vp, Color gold)
{
    Color subtle={gold.r, gold.g, gold.b, 85};
    DrawRing({vp.x-20.f, vp.y-20.f}, 110.f, 111.5f, 0.f, 95.f, 24, subtle);
    DrawRing({vp.x-10.f, vp.y-35.f}, 145.f, 146.5f, 0.f, 95.f, 24, subtle);
    DrawRing({vp.x+vp.width+20.f, vp.y+vp.height+20.f}, 110.f, 111.5f, 180.f, 275.f, 24, subtle);
    DrawRing({vp.x+vp.width+10.f, vp.y+vp.height+35.f}, 145.f, 146.5f, 180.f, 275.f, 24, subtle);
}

void LoginScreen::render(Page& page, ScreenManager& screens)
{
    drawCornerAccents(page.viewport, paint(page.palette.accent));
    page.space(addAccount_ ? 12.f : 34.f);
    Rectangle mark=page.row(64, 12);
    Color gold=paint(page.palette.accent);
    int fWidth=textWidth("F", 56);
    int fx=static_cast<int>(mark.x+(mark.width-static_cast<float>(fWidth))/2.f);
    int fy=static_cast<int>(mark.y+4);
    drawText("F", fx, fy, 56, gold);
    drawSparkle(static_cast<float>(fx+fWidth)+6.f, static_cast<float>(fy+10), 6.f, gold);
    Rectangle titleRow=page.row(46, 8);
    drawCenteredText(addAccount_ ? "Add account" : "FASTagram", titleRow, 38, paint(page.palette.text));
    Rectangle subRow=page.row(24, 28);
    drawCenteredText(addAccount_ ? "Sign in to another account on this computer." : "Connect beyond classrooms.",
                     subRow, 16, paint(page.palette.muted));
    page.field(username_, "Username", 24);
    bool enter=page.field(password_, "Password", 128, true);
    page.space(6);
    if(page.button("Sign in", true) || enter)
    {
        if(ui_.perform([this]() { ui_.data.session.open(ui_.data.users.login(username_, password_)); }, "", false))
        {
            screens.setActive(true);
            username_.clear();
            password_.clear();
            ui_.focus=nullptr;
        }
    }
    Rectangle orRow=page.row(24, 8);
    float midY=orRow.y+orRow.height/2.f;
    float midX=orRow.x+orRow.width/2.f;
    DrawLineEx({orRow.x+12.f, midY}, {midX-20.f, midY}, 1.f, paint(page.palette.border));
    DrawLineEx({midX+20.f, midY}, {orRow.x+orRow.width-12.f, midY}, 1.f, paint(page.palette.border));
    drawCenteredText("or", orRow, 14, paint(page.palette.muted));
    if(page.button("Create a student account"))
    {
        screens.push(new SignupScreen(ui_));
    }
    page.space(14);
    if(ui_.demoAvailable)
    {
        Rectangle demoRow=page.row(22, 4);
        drawCenteredText("Demo sign-in   ayesha  /  campus26", demoRow, 14, paint(page.palette.muted));
    }
}
