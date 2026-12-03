#include "Avatar.h"
#include "ui/Draw.h"

void Avatar::draw() const
{
    const Palette& p=Theme::current().palette();
    int size=static_cast<int>(bounds_.height*.43f);
    Vector2 center={bounds_.x+bounds_.width/2, bounds_.y+bounds_.height/2};
    DrawCircleV(center, bounds_.width/2, paint(p.hover));
    char initial[2]={'?', '\0'};
    if(!display_.empty())
    {
        char c=display_[0];
        if(c>='a' && c<='z')
        {
            c=static_cast<char>(c-'a'+'A');
        }
        initial[0]=c;
    }
    drawText(initial, static_cast<int>(center.x)-textWidth(initial, size)/2,
             static_cast<int>(center.y)-size/2, size, paint(p.accent));
}
