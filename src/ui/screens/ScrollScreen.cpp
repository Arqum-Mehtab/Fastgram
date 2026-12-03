#include "ScrollScreen.h"

ScrollScreen::ScrollScreen(UiContext& context, const std::string& title)
    : Screen(title), ui_(context)
{
}

void ScrollScreen::draw(Rectangle content, ScreenManager& screens)
{
    Page page(ui_, content, scroll_);
    render(page, screens);
}
