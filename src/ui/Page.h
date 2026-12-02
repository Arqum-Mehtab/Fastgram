#pragma once
#include "UiContext.h"
#include "ui/Draw.h"
#include "ui/widgets/ScrollView.h"
#include <string>

class Page
{
public:
    Page(UiContext& ui, Rectangle viewport, ScrollView& scroll, float padding=18.f);
    ~Page();
    Page(const Page&)=delete;
    Page& operator=(const Page&)=delete;
    Rectangle row(float height, float gap=10);
    Rectangle region(float height) const;
    static Rectangle part(Rectangle row, int index, int count);
    void space(float amount)
    {
        y_+=amount;
    }
    void heading(const std::string& title, int size=29);
    void text(const std::string& value, int size=16, bool muted=true);
    bool button(const std::string& value, bool primary=false);
    bool button(Rectangle at, const std::string& value, bool primary=false);
    bool toggle(const std::string& label, bool value);
    bool field(std::string& value, const std::string& title, std::size_t limit, bool secret=false);
    bool interactive(Rectangle area) const;
    UiContext& ui;
    const Palette& palette;
    const Rectangle viewport;
private:
    ScrollView& scroll_;
    float padding_;
    float y_;
    float offset_;
};
