#pragma once
#include "ScrollScreen.h"
#include <string>

class ImagePickerScreen final : public ScrollScreen
{
public:
    typedef bool (*ChooseFn)(const std::string& path, void* context);

    ImagePickerScreen(UiContext& ui, ChooseFn choose, void* context);
private:
    void render(Page& page, ScreenManager& screens) override;
    ChooseFn choose_;
    void* context_;
};
