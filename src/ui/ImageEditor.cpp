#include "ImageEditor.h"
#include "ui/widgets/Slider.h"
#include <algorithm>
#include <utility>

namespace ftg {
ImageEditor::~ImageEditor() { clear(); }
ImageEditor::ImageEditor(ImageEditor&& source) noexcept { *this = std::move(source); }
ImageEditor& ImageEditor::operator=(ImageEditor&& source) noexcept {
    if (this == &source) return *this;
    clear();
    source_ = std::move(source.source_);
    preview_ = std::exchange(source.preview_, {});
    name_ = std::move(source.name_);
    x_ = source.x_; y_ = source.y_; size_ = source.size_; strengths_ = source.strengths_; stale_ = source.stale_;
    return *this;
}
void ImageEditor::open(const std::filesystem::path& file) {
    auto source = ImageStore::load(file);
    clear();
    source_ = std::move(source);
    name_ = file.filename().u8string();
}
void ImageEditor::clear() {
    if (preview_.id && IsWindowReady()) UnloadTexture(preview_);
    preview_ = {};
    source_ = OwnedImage{};
    name_.clear();
    x_ = y_ = .5f; size_ = 1; strengths_ = {}; stale_ = true;
}
OwnedImage ImageEditor::render(int maxSide) const {
    auto final = ImageStore::square(source_, x_, y_, size_, maxSide);
    for (std::size_t i = 0; i < strengths_.size(); ++i)
        ImageFilter(static_cast<FilterKind>(i), strengths_[i])(final);
    return final;
}
void ImageEditor::draw(Page& page) {
    if (!loaded()) return;
    if (stale_) {
        if (preview_.id) UnloadTexture(preview_);
        preview_ = LoadTextureFromImage(render(480).get());
        if (preview_.id) SetTextureFilter(preview_, TEXTURE_FILTER_BILINEAR);
        stale_ = false;
    }
    auto box = page.region(0);
    const float side = std::min(box.width, 240.f);
    box = page.row(side);
    const auto x = box.x + (box.width - side) / 2;
    if (preview_.id) DrawTexturePro(preview_, {0, 0, static_cast<float>(preview_.width), static_cast<float>(preview_.height)},
        {x, box.y, side, side}, {}, 0, WHITE);
    page.text(filename(), 13);
    const auto slider = [&](const char* title, float& value, float low, float high) {
        const auto row = page.row(30, 3);
        label(title, {row.x, row.y + 7, 118, 25}, 14, page.palette.text);
        const Rectangle track{row.x + 120, row.y, row.width - 120, row.height};
        Slider control(track, value, low, high);
        control.allowInput(page.interactive(track));
        control.draw();
        if (control.adjust(value)) stale_ = true;
    };
    slider("Crop scale", size_, .2f, 1);
    slider("Crop horizontal", x_, 0, 1);
    slider("Crop vertical", y_, 0, 1);
    slider("Grayscale", strengths_[0], 0, 1);
    slider("Brightness", strengths_[1], -1, 1);
    slider("Contrast", strengths_[2], -1, 1);
    slider("Blur", strengths_[3], 0, 1);
    if (page.button("Reset crop and filters")) { x_ = y_ = .5f; size_ = 1; strengths_ = {}; stale_ = true; }
}
}
