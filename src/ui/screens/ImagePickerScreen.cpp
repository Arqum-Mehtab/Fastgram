#include "ImagePickerScreen.h"
#include "ScreenManager.h"

namespace ftg {
ImagePickerScreen::ImagePickerScreen(UiContext& ui, Choose choose)
    : ScrollScreen(ui, "Choose image"), choose_(std::move(choose)) {}
void ImagePickerScreen::render(Page& page, ScreenManager& screens) {
    page.heading("Choose an image");
    page.text("Pick a bundled image or place your own in the data/import folder. You can also drop a file here.");
    for (const auto& dropped : ui_.dropped) {
        if (choose_(dropped)) { screens.back(); return; }
    }
    const auto choices = ui_.images.choices();
    if (choices.empty()) page.text("No images in the folder.");
    for (const auto& file : choices) {
        if (page.button(file.stem().u8string()) && choose_(file)) { screens.back(); return; }
    }
}
}
