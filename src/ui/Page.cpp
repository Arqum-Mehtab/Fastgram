#include "Page.h"
#include "ui/widgets/Button.h"
#include "ui/widgets/TextBox.h"
#include "ui/widgets/Toggle.h"
#include <algorithm>

namespace ftg {
Page::Page(UiContext& context, Rectangle area, ScrollView& scroll, float padding)
    : ui(context), palette(Theme::current().palette()), viewport(area), scroll_(scroll), padding_(padding) {
    scroll_.setBounds(area);
    scroll_.allowInput(!ui.blockInput);
    offset_ = scroll_.begin();
    y_ = viewport.y + padding_ - offset_;
}
Page::~Page() { scroll_.finish(y_ - viewport.y + offset_ + padding_); }
Rectangle Page::region(float height) const { return {viewport.x + padding_, y_, viewport.width - 2 * padding_, height}; }
Rectangle Page::row(float height, float gap) {
    const auto rect = region(height);
    y_ += height + gap;
    return rect;
}
Rectangle Page::part(Rectangle r, int index, int count) {
    constexpr float gap = 6;
    const float width = (r.width - gap * static_cast<float>(count - 1)) / static_cast<float>(count);
    return {r.x + (width + gap) * static_cast<float>(index), r.y, width, r.height};
}
void Page::heading(std::string_view title, int size) { label(title, row(static_cast<float>(size + 4), 12), size, palette.text); }
void Page::text(std::string_view value, int size, bool muted) {
    const auto tone = muted ? palette.muted : palette.text;
    const auto area = region(10000);
    const auto used = paragraph(value, area, size, tone);
    y_ += used + 8;
}
bool Page::interactive(Rectangle area) const {
    const auto cursor = GetMousePosition();
    const bool overToast = ui.toast.visible() && cursor.y >= viewport.y + viewport.height - 57;
    return !ui.blockInput && !overToast && CheckCollisionPointRec(cursor, viewport) && CheckCollisionPointRec(cursor, area);
}
bool Page::button(std::string value, bool primary) { return button(row(42), std::move(value), primary); }
bool Page::button(Rectangle at, std::string value, bool primary) {
    if (interactive(at) && static_cast<float>(textWidth(value.c_str(), 16)) > at.width - 12) ui.tooltip = value;
    Button control(at, std::move(value), primary);
    control.allowInput(interactive(at));
    control.draw();
    return control.clicked();
}
bool Page::toggle(std::string_view name, bool value) {
    const auto r = row(34);
    label(name, {r.x, r.y + 7, r.width - 62, 34}, 17, palette.text);
    const Rectangle toggleBounds{r.x + r.width - 53, r.y + 3, 53, 27};
    Toggle control(toggleBounds, value);
    control.allowInput(interactive(toggleBounds));
    control.draw();
    return control.clicked();
}
bool Page::field(std::string& value, std::string_view title, std::size_t limit, bool secret) {
    label(title, row(18, 5), 15, palette.text);
    const auto rect = row(44, 12);
    const bool inside = interactive(rect);
    if (inside && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) ui.focus = &value;
    const bool focus = !ui.blockInput && ui.focus == &value;
    TextBox box(rect, value, std::string{}, limit, secret, focus);
    ui.fields.push_back(&value);
    box.allowInput(inside);
    bool selected = ui.selection == &value;
    box.edit(ui.keys, selected);
    if (focus) ui.selection = selected ? &value : nullptr;
    box.draw();
    return focus && ui.pressed(KEY_ENTER);
}
}
