#include "TagScreen.h"
namespace ftg {
TagScreen::TagScreen(UiContext& ui, std::string tag) : ScrollScreen(ui, "#" + tag), tag_(std::move(tag)) {}
void TagScreen::render(Page& page, ScreenManager& screens) {
    page.heading("#" + tag_);
    const auto results = ui_.data.posts.tagged(ui_.me(), tag_);
    if (results.empty()) page.text("There are no visible posts with this tag.");
    for (const auto* post : results) cards_.draw(page, screens, *post);
}
}
