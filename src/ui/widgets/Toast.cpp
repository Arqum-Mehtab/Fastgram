#include "Toast.h"
#include "Button.h"
#include "ui/Draw.h"

void Toast::show(const std::string& message, double seconds, UndoFn undo, void* context)
{
    message_=message;
    expires_=GetTime()+seconds;
    undo_=undo;
    context_=context;
}

bool Toast::visible() const
{
    return GetTime()<expires_;
}

void Toast::draw() const
{
    if(!visible())
    {
        return;
    }
    const Palette& p=Theme::current().palette();
    DrawRectangleRounded(bounds_, .32f, 10, paint(p.text));
    Rectangle msgRect={bounds_.x+12, bounds_.y+12, bounds_.width-(undo_!=nullptr ? 100.f : 24.f), 24};
    label(message_, msgRect, 16, p.background);
    if(undo_!=nullptr)
    {
        Rectangle undoRect={bounds_.x+bounds_.width-75, bounds_.y+5, 69, bounds_.height-10};
        Button(undoRect, "Undo").draw();
    }
}

void Toast::update()
{
    if(!visible())
    {
        undo_=nullptr;
        context_=nullptr;
        return;
    }
    Rectangle undoRect={bounds_.x+bounds_.width-75, bounds_.y+5, 69, bounds_.height-10};
    Button undo(undoRect, "Undo");
    if(undo_==nullptr || !undo.clicked())
    {
        return;
    }
    UndoFn perform=undo_;
    void* ctx=context_;
    undo_=nullptr;
    context_=nullptr;
    expires_=0;
    perform(ctx);
}
