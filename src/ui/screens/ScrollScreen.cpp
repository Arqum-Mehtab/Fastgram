#include "ScrollScreen.h"
namespace ftg {
ScrollScreen::ScrollScreen(UiContext& context, std::string title) : Screen(std::move(title)), ui_(context) {}
void ScrollScreen::draw(Rectangle content, ScreenManager& screens) {
    Page page(ui_, content, scroll_);
    render(page, screens);
}
}
