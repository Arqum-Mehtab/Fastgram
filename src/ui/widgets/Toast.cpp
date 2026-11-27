#include "Toast.h"
#include "Button.h"
#include "ui/Draw.h"

namespace ftg {
void Toast::show(std::string message, double seconds, std::function<void()> undo) {
    message_ = std::move(message);
    expires_ = GetTime() + seconds;
    undo_ = std::move(undo);
}
bool Toast::visible() const { return GetTime() < expires_; }
void Toast::draw() const {
    if (!visible()) return;
    const auto& p = Theme::current().palette();
    DrawRectangleRounded(bounds_, .32f, 10, paint(p.text));
    label(message_, {bounds_.x + 12, bounds_.y + 12, bounds_.width - (undo_ ? 100.f : 24.f), 24}, 16, p.background);
    if (undo_) Button({bounds_.x + bounds_.width - 75, bounds_.y + 5, 69, bounds_.height - 10}, "Undo").draw();
}
void Toast::update() {
    if (!visible()) { undo_ = {}; return; }
    const Button undo({bounds_.x + bounds_.width - 75, bounds_.y + 5, 69, bounds_.height - 10}, "Undo");
    if (!undo_ || !undo.clicked()) return;
    auto perform = std::move(undo_);
    undo_ = {};
    expires_ = 0;
    perform();
}
}
