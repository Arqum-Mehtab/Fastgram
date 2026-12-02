#include "Page.h"
#include "ui/widgets/Button.h"
#include "ui/widgets/TextBox.h"
#include "ui/widgets/Toggle.h"

Page::Page(UiContext& context, Rectangle area, ScrollView& scroll, float padding)
    : ui(context), palette(Theme::current().palette()), viewport(area), scroll_(scroll), padding_(padding)
{
    scroll_.setBounds(area);
    scroll_.allowInput(!ui.blockInput);
    offset_=scroll_.begin();
    y_=viewport.y+padding_-offset_;
}

Page::~Page()
{
    scroll_.finish(y_-viewport.y+offset_+padding_);
}

Rectangle Page::region(float height) const
{
    Rectangle r={viewport.x+padding_, y_, viewport.width-2*padding_, height};
    return r;
}

Rectangle Page::row(float height, float gap)
{
    Rectangle rect=region(height);
    y_+=height+gap;
    return rect;
}

Rectangle Page::part(Rectangle r, int index, int count)
{
    float gap=6;
    float width=(r.width-gap*static_cast<float>(count-1))/static_cast<float>(count);
    Rectangle res={r.x+(width+gap)*static_cast<float>(index), r.y, width, r.height};
    return res;
}

void Page::heading(const std::string& title, int size)
{
    label(title, row(static_cast<float>(size+4), 12), size, palette.text);
}

void Page::text(const std::string& value, int size, bool muted)
{
    Tone tone=muted ? palette.muted : palette.text;
    Rectangle area=region(10000);
    float used=paragraph(value, area, size, tone);
    y_+=used+8;
}

bool Page::interactive(Rectangle area) const
{
    Vector2 cursor=GetMousePosition();
    bool overToast=ui.toast.visible() && cursor.y>=viewport.y+viewport.height-57;
    return !ui.blockInput && !overToast && CheckCollisionPointRec(cursor, viewport) && CheckCollisionPointRec(cursor, area);
}

bool Page::button(const std::string& value, bool primary)
{
    return button(row(42), value, primary);
}

bool Page::button(Rectangle at, const std::string& value, bool primary)
{
    if(interactive(at) && static_cast<float>(textWidth(value.c_str(), 16))>at.width-12)
    {
        ui.tooltip=value;
    }
    Button control(at, value, primary);
    control.allowInput(interactive(at));
    control.draw();
    return control.clicked();
}

bool Page::toggle(const std::string& name, bool value)
{
    Rectangle r=row(34);
    Rectangle lbl={r.x, r.y+7, r.width-62, 34};
    label(name, lbl, 17, palette.text);
    Rectangle toggleBounds={r.x+r.width-53, r.y+3, 53, 27};
    Toggle control(toggleBounds, value);
    control.allowInput(interactive(toggleBounds));
    control.draw();
    return control.clicked();
}

bool Page::field(std::string& value, const std::string& title, std::size_t limit, bool secret)
{
    label(title, row(18, 5), 15, palette.text);
    Rectangle rect=row(44, 12);
    bool inside=interactive(rect);
    if(inside && IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
    {
        ui.focus=&value;
    }
    bool focus=!ui.blockInput && ui.focus==&value;
    TextBox box(rect, value, "", limit, secret, focus);
    ui.fields.push_back(&value);
    box.allowInput(inside);
    bool selected=ui.selection==&value;
    box.edit(ui.keys, selected);
    if(focus)
    {
        ui.selection=selected ? &value : nullptr;
    }
    box.draw();
    return focus && ui.pressed(KEY_ENTER);
}
