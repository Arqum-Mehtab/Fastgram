#include "TagScreen.h"

TagScreen::TagScreen(UiContext& ui, const std::string& tag)
    : ScrollScreen(ui, "#"+tag), tag_(tag)
{
}

void TagScreen::render(Page& page, ScreenManager& screens)
{
    page.heading("#"+tag_);
    DynamicArray<const Post*> results=ui_.data.posts.tagged(ui_.me(), tag_);
    if(results.empty())
    {
        page.text("There are no visible posts with this tag.");
    }
    for(int i=0;i<results.size();i++)
    {
        cards_.draw(page, screens, *results[i]);
    }
}
