#include "HomeScreen.h"
#include "CampusScreen.h"
#include "ScreenManager.h"

namespace ftg {
HomeScreen::HomeScreen(UiContext& context) : ScrollScreen(context, "Home") {}
void HomeScreen::render(Page& page, ScreenManager& screens) {
    page.heading("Home");
    const auto modes = page.row(36, 15);
    const char* names[]{"Newest", "Most liked", "Following"};
    for (int i = 0; i < 3; ++i) {
        const auto mode = static_cast<FeedSort>(i);
        if (page.button(Page::part(modes, i, 3), names[i], sort_ == mode)) sort_ = mode;
    }
    const auto posts = ui_.data.posts.home(ui_.me(), sort_);
    const bool notice = !posts.empty() && posts.front()->pinned();
    if (notice) {
        for (const auto* item : posts) {
            if (!item->pinned()) break;
            const auto panel = page.row(94, 15);
            const bool over = page.interactive(panel);
            card(panel, over ? page.palette.hover : page.palette.input, page.palette.border);
            label("PINNED NOTICE   /   CAMPUS BOARD",
                 {panel.x + 13, panel.y + 13, panel.width - 26, 18}, 14, page.palette.accent);
            paragraph(item->caption(), {panel.x + 13, panel.y + 37, panel.width - 26, 49}, 16, page.palette.text);
            if (over) {
                SetMouseCursor(MOUSE_CURSOR_POINTING_HAND);
                if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) screens.push(std::make_unique<CampusScreen>(ui_));
            }
        }
    } else if (page.button("Open campus board")) {
        screens.push(std::make_unique<CampusScreen>(ui_));
    }
    bool any = false;
    for (const auto* post : posts) {
        if (post->pinned()) continue;
        cards_.draw(page, screens, *post);
        any = true;
    }
    if (!any) {
        page.space(7);
        page.heading("Your feed is quiet", 21);
        page.text("Follow people on campus to see their posts here.");
        if (page.button("Explore campus", true)) screens.select(Tab::Explore);
    }
}
}
