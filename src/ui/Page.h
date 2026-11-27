#pragma once
#include "UiContext.h"
#include "ui/Draw.h"
#include "ui/widgets/ScrollView.h"

namespace ftg {
class Page {
public:
    Page(UiContext& ui, Rectangle viewport, ScrollView& scroll, float padding = 18.f);
    ~Page();
    Page(const Page&) = delete;
    Page& operator=(const Page&) = delete;
    Rectangle row(float height, float gap = 10);
    Rectangle region(float height) const;
    static Rectangle part(Rectangle row, int index, int count);
    void space(float amount) { y_ += amount; }
    void heading(std::string_view title, int size = 29);
    void text(std::string_view value, int size = 16, bool muted = true);
    bool button(std::string value, bool primary = false);
    bool button(Rectangle at, std::string value, bool primary = false);
    bool toggle(std::string_view label, bool value);
    bool field(std::string& value, std::string_view title, std::size_t limit, bool secret = false);
    bool interactive(Rectangle area) const;
    UiContext& ui;
    const Palette& palette;
    const Rectangle viewport;
private:
    ScrollView& scroll_;
    float padding_, y_, offset_;
};
}
