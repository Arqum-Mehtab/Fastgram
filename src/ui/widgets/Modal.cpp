#include "Modal.h"
#include "Button.h"
#include "ui/Draw.h"
#include <algorithm>

namespace ftg {
void Modal::open(std::string title, std::string message, std::function<void()> confirm) {
    title_ = std::move(title); message_ = std::move(message); confirm_ = std::move(confirm);
    visible_ = true;
}
void Modal::close() { visible_ = false; confirm_ = {}; }
Rectangle Modal::panel() const {
    const float width = std::min(405.f, bounds_.width - 32.f);
    return {bounds_.x + (bounds_.width - width) / 2, bounds_.y + (bounds_.height - 264.f) / 2, width, 264.f};
}
void Modal::draw() const {
    if (!visible_) return;
    const auto box = panel();
    const auto& p = Theme::current().palette();
    DrawRectangleRec(bounds_, {0, 0, 0, 135});
    DrawRectangleRounded(box, .16f, 12, paint(p.surface));
    label(title_, {box.x + 18, box.y + 18, box.width - 36, 30}, 23, p.text);
    paragraph(message_, {box.x + 18, box.y + 62, box.width - 36, 139}, 16, p.muted);
    const auto half = (box.width - 46) / 2;
    if (confirm_) Button({box.x + 18, box.y + 209, half, 38}, "Cancel").draw();
    Button({box.x + 28 + half, box.y + 209, half, 38}, confirm_ ? "Confirm" : "Close", true).draw();
}
void Modal::update() {
    if (!visible_) return;
    const auto box = panel();
    const auto half = (box.width - 46) / 2;
    if (confirm_ && Button({box.x + 18, box.y + 209, half, 38}, "Cancel").clicked()) { close(); return; }
    if (Button({box.x + 28 + half, box.y + 209, half, 38}, "Close").clicked()) {
        auto action = std::move(confirm_);
        close();
        if (action) action();
    }
}
}
