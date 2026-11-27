#include "ScrollView.h"
#include <algorithm>

namespace ftg {
void ScrollView::jump(float offset) { offset_ = target_ = std::clamp(offset, 0.f, limit_); }
float ScrollView::begin() {
    if (hovered()) {
        target_ = std::clamp(target_ - GetMouseWheelMove() * 61.f, 0.f, limit_);
    }
    offset_ += (target_ - offset_) * std::min(1.f, GetFrameTime() * 18.f);
    BeginScissorMode(static_cast<int>(bounds_.x), static_cast<int>(bounds_.y),
                     static_cast<int>(bounds_.width), static_cast<int>(bounds_.height));
    return offset_;
}
void ScrollView::finish(float contentHeight) {
    limit_ = std::max(0.f, contentHeight - bounds_.height);
    offset_ = std::min(offset_, limit_);
    target_ = std::min(target_, limit_);
    EndScissorMode();
    draw();
}
void ScrollView::draw() const {
    if (limit_ <= 0 || bounds_.height <= 0) return;
    const float thumb = std::max(20.f, bounds_.height * bounds_.height / (bounds_.height + limit_));
    const float top = bounds_.y + (bounds_.height - thumb) * offset_ / limit_;
    DrawRectangleRounded({bounds_.x + bounds_.width - 5.f, top, 3.f, thumb}, 0.8f, 4,
                         paint(Theme::current().palette().border));
}
}
