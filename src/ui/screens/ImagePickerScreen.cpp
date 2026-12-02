#include "ImagePickerScreen.h"
#include "ScreenManager.h"

static std::string fileStem(const std::string& path)
{
    std::size_t slash=path.find_last_of("/\\");
    std::size_t start=slash==std::string::npos ? 0 : slash+1;
    std::size_t dot=path.find_last_of('.');
    if(dot==std::string::npos || dot<start)
    {
        return path.substr(start);
    }
    return path.substr(start, dot-start);
}

ImagePickerScreen::ImagePickerScreen(UiContext& ui, ChooseFn choose, void* context)
    : ScrollScreen(ui, "Choose image"), choose_(choose), context_(context)
{
}

void ImagePickerScreen::render(Page& page, ScreenManager& screens)
{
    page.heading("Choose an image");
    page.text("Pick a bundled image or place your own in the data/import folder. You can also drop a file here.");
    for(int i=0;i<ui_.dropped.size();i++)
    {
        if(choose_(ui_.dropped[i], context_))
        {
            screens.back();
            return;
        }
    }
    DynamicArray<std::string> choices=ui_.images.choices();
    if(choices.empty())
    {
        page.text("No images in the folder.");
    }
    for(int i=0;i<choices.size();i++)
    {
        if(page.button(fileStem(choices[i])) && choose_(choices[i], context_))
        {
            screens.back();
            return;
        }
    }
}
