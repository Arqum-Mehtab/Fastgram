#pragma once
#include "ScrollScreen.h"
#include "ui/ImageEditor.h"

namespace ftg {
class NewPostScreen final : public ScrollScreen {
public:
    explicit NewPostScreen(UiContext& ui, Id group = 0, PostType type = PostType::Text);
private:
    void render(Page& page, ScreenManager& screens) override;
    bool choose(const std::filesystem::path& file);
    void publish(ScreenManager& screens);
    PostType type_;
    Id group_;
    std::string caption_, title_, place_;
    std::array<std::string, 4> options_;
    std::vector<ImageEditor> pictures_;
    std::size_t selected_ = 0;
    bool found_ = false;
};
}
