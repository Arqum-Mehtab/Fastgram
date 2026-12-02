#pragma once
#include "Widget.h"

class ScrollView final : public Widget
{
public:
    explicit ScrollView(Rectangle bounds) : Widget(bounds) {}
    float begin();
    void finish(float contentHeight);
    void draw() const override;
    void reset()
    {
        offset_=0;
        target_=0;
        limit_=0;
    }
    void toEnd()
    {
        offset_=limit_;
        target_=limit_;
    }
    void jump(float offset);
    float offset() const
    {
        return offset_;
    }
    void setBounds(Rectangle area)
    {
        bounds_=area;
    }
private:
    float offset_=0;
    float limit_=0;
    float target_=0;
};
