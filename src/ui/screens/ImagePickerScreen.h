#pragma once
#include "ScrollScreen.h"
#include <functional>
namespace ftg {
class ImagePickerScreen final : public ScrollScreen {
public:
    using Choose = std::function<bool(const std::filesystem::path&)>;
    ImagePickerScreen(UiContext& ui, Choose choose);
private:
    void render(Page& page, ScreenManager& screens) override;
    Choose choose_;
};
}
