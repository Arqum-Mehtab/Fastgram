#include "ScrollView.h"

static float clampFloat(float v, float lo, float hi)
{
    if(v<lo)
    {
        return lo;
    }
    if(v>hi)
    {
        return hi;
    }
    return v;
}

void ScrollView::jump(float offset)
{
    float clamped=clampFloat(offset, 0.f, limit_);
    offset_=clamped;
    target_=clamped;
}

float ScrollView::begin()
{
    if(hovered())
    {
        target_=clampFloat(target_-GetMouseWheelMove()*61.f, 0.f, limit_);
    }
    float dt=GetFrameTime()*18.f;
    if(dt>1.f)
    {
        dt=1.f;
    }
    offset_+=(target_-offset_)*dt;
    BeginScissorMode(static_cast<int>(bounds_.x), static_cast<int>(bounds_.y),
                     static_cast<int>(bounds_.width), static_cast<int>(bounds_.height));
    return offset_;
}

void ScrollView::finish(float contentHeight)
{
    limit_=contentHeight-bounds_.height;
    if(limit_<0.f)
    {
        limit_=0.f;
    }
    if(offset_>limit_)
    {
        offset_=limit_;
    }
    if(target_>limit_)
    {
        target_=limit_;
    }
    EndScissorMode();
    draw();
}

void ScrollView::draw() const
{
    if(limit_<=0 || bounds_.height<=0)
    {
        return;
    }
    float thumb=bounds_.height*bounds_.height/(bounds_.height+limit_);
    if(thumb<20.f)
    {
        thumb=20.f;
    }
    float top=bounds_.y+(bounds_.height-thumb)*offset_/limit_;
    Rectangle bar={bounds_.x+bounds_.width-5.f, top, 3.f, thumb};
    DrawRectangleRounded(bar, 0.8f, 4, paint(Theme::current().palette().border));
}
