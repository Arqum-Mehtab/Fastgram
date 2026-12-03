#include "Modal.h"
#include "Button.h"
#include "ui/Draw.h"

void Modal::open(const std::string& title, const std::string& message, ConfirmFn confirm, void* context)
{
    title_=title;
    message_=message;
    confirm_=confirm;
    context_=context;
    visible_=true;
}

void Modal::close()
{
    visible_=false;
    confirm_=nullptr;
    context_=nullptr;
}

Rectangle Modal::panel() const
{
    float width=bounds_.width-32.f;
    if(width>405.f)
    {
        width=405.f;
    }
    Rectangle r={bounds_.x+(bounds_.width-width)/2, bounds_.y+(bounds_.height-264.f)/2, width, 264.f};
    return r;
}

void Modal::draw() const
{
    if(!visible_)
    {
        return;
    }
    Rectangle box=panel();
    const Palette& p=Theme::current().palette();
    Color dim={0, 0, 0, 135};
    DrawRectangleRec(bounds_, dim);
    DrawRectangleRounded(box, .16f, 12, paint(p.surface));
    Rectangle titleRect={box.x+18, box.y+18, box.width-36, 30};
    label(title_, titleRect, 23, p.text);
    Rectangle msgRect={box.x+18, box.y+62, box.width-36, 139};
    paragraph(message_, msgRect, 16, p.muted);
    float half=(box.width-46)/2;
    if(confirm_!=nullptr)
    {
        Rectangle cancelRect={box.x+18, box.y+209, half, 38};
        Button(cancelRect, "Cancel").draw();
    }
    Rectangle okRect={box.x+28+half, box.y+209, half, 38};
    Button(okRect, confirm_!=nullptr ? "Confirm" : "Close", true).draw();
}

void Modal::update()
{
    if(!visible_)
    {
        return;
    }
    Rectangle box=panel();
    float half=(box.width-46)/2;
    Rectangle cancelRect={box.x+18, box.y+209, half, 38};
    if(confirm_!=nullptr && Button(cancelRect, "Cancel").clicked())
    {
        close();
        return;
    }
    Rectangle okRect={box.x+28+half, box.y+209, half, 38};
    if(Button(okRect, "Close").clicked())
    {
        ConfirmFn action=confirm_;
        void* ctx=context_;
        close();
        if(action!=nullptr)
        {
            action(ctx);
        }
    }
}
