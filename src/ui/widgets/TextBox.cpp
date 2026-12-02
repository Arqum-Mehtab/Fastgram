#include "TextBox.h"
#include "ui/Draw.h"
#include "core/TextParser.h"

TextBox::TextBox(Rectangle bounds, std::string& value, const std::string& placeholder,
                 std::size_t limit, bool secret, bool focused)
    : Widget(bounds), value_(value), placeholder_(placeholder), limit_(limit),
      secret_(secret), focused_(focused)
{
}

static void insertCodepoint(std::string& value, bool& selected, std::size_t limit, int code)
{
    if(code<32 || code==127)
    {
        return;
    }
    if(selected)
    {
        value.clear();
        selected=false;
    }
    if(textLength(value)>=limit)
    {
        return;
    }
    int bytes=0;
    const char* utf8=CodepointToUTF8(code, &bytes);
    value.append(utf8, static_cast<std::size_t>(bytes));
}

void TextBox::edit(const DynamicArray<int>& keys, bool& selected)
{
    if(!focused_)
    {
        return;
    }
    bool control=IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL) ||
        keys.contains(KEY_LEFT_CONTROL) || keys.contains(KEY_RIGHT_CONTROL);
    if(control && keys.contains(KEY_A))
    {
        selected=true;
    }
    if((keys.contains(KEY_BACKSPACE) || IsKeyPressedRepeat(KEY_BACKSPACE) || keys.contains(KEY_DELETE)) && selected)
    {
        value_.clear();
        selected=false;
    }
    else if((keys.contains(KEY_BACKSPACE) || IsKeyPressedRepeat(KEY_BACKSPACE)) && !value_.empty())
    {
        std::size_t end=value_.size()-1;
        while(end>0 && (static_cast<unsigned char>(value_[end]) & 0xc0)==0x80)
        {
            end--;
        }
        value_.erase(end);
    }
    if(control && keys.contains(KEY_V))
    {
        const char* clipboard=GetClipboardText();
        if(clipboard!=nullptr)
        {
            std::string remaining=clipboard;
            std::size_t pos=0;
            while(pos<remaining.size())
            {
                int bytes=0;
                int code=GetCodepoint(remaining.c_str()+pos, &bytes);
                if(bytes<=0 || pos+static_cast<std::size_t>(bytes)>remaining.size())
                {
                    break;
                }
                insertCodepoint(value_, selected, limit_, code);
                pos+=static_cast<std::size_t>(bytes);
            }
        }
    }
    for(int code=GetCharPressed();code!=0;code=GetCharPressed())
    {
        if(!control)
        {
            insertCodepoint(value_, selected, limit_, code);
        }
    }
}

void TextBox::draw() const
{
    const Palette& p=Theme::current().palette();
    if(hovered())
    {
        SetMouseCursor(MOUSE_CURSOR_IBEAM);
    }
    DrawRectangleRounded(bounds_, 0.32f, 8, paint(p.input));
    DrawRectangleRoundedLinesEx(bounds_, 0.32f, 8, focused_ ? 1.8f : 1.f, paint(focused_ ? p.accent : p.border));
    std::string visible=value_.empty() ? placeholder_ : (secret_ ? std::string(textLength(value_), '*') : value_);
    int font=18;
    float available=bounds_.width-27.f;
    while(!visible.empty() && static_cast<float>(textWidth(visible.c_str(), font))>available)
    {
        if(value_.empty())
        {
            visible.pop_back();
            continue;
        }
        std::size_t next=1;
        while(next<visible.size() && (static_cast<unsigned char>(visible[next]) & 0xc0)==0x80)
        {
            next++;
        }
        visible.erase(0, next);
    }
    int x=static_cast<int>(bounds_.x+13.f);
    int y=static_cast<int>(bounds_.y+(bounds_.height-font)/2);
    drawText(visible.c_str(), x, y, font, paint(value_.empty() ? p.muted : p.text));
    if(focused_ && static_cast<int>(GetTime()*2)%2==0)
    {
        int caret=x+(value_.empty() ? 0 : textWidth(visible.c_str(), font)+2);
        DrawLine(caret, y, caret, y+font, paint(p.accent));
    }
}
