#include "Draw.h"
#include "core/DynamicArray.h"
#include <fstream>

static Font regular{};
static Font bold{};
static const float spacing=.15f;

static Font fontFor(int size)
{
    return (size>=22 && bold.texture.id!=0) ? bold : regular;
}

static Font loadFontFile(const std::string& path)
{
    std::ifstream stream(path.c_str(), std::ios::binary | std::ios::ate);
    std::streampos length=stream.tellg();
    if(length<=0 || length>4*1024*1024)
    {
        return Font{};
    }
    int byteCount=static_cast<int>(length);
    unsigned char* bytes=new unsigned char[byteCount];
    stream.seekg(0);
    if(!stream.read(reinterpret_cast<char*>(bytes), byteCount))
    {
        delete[] bytes;
        return Font{};
    }
    DynamicArray<int> codes;
    for(int code=32;code<=383;code++)
    {
        codes.push_back(code);
    }
    Font font=LoadFontFromMemory(".ttf", bytes, byteCount, 48, codes.begin(), codes.size());
    delete[] bytes;
    if(font.texture.id==GetFontDefault().texture.id)
    {
        return Font{};
    }
    if(font.texture.id!=0)
    {
        SetTextureFilter(font.texture, TEXTURE_FILTER_BILINEAR);
    }
    return font;
}

static void drawLine(const std::string& text, Rectangle bounds, int size, Tone tone)
{
    drawText(text.c_str(), static_cast<int>(bounds.x), static_cast<int>(bounds.y), size, paint(tone));
}

void initializeDrawing(const std::string& fonts)
{
    std::string sep=(!fonts.empty() && (fonts.back()=='/' || fonts.back()=='\\')) ? "" : "/";
    regular=loadFontFile(fonts+sep+"Inter/static/Inter_18pt-Regular.ttf");
    if(regular.texture.id==0)
    {
        regular=loadFontFile(fonts+sep+"DejaVuSans.ttf");
    }
    bold=loadFontFile(fonts+sep+"Playfair_Display/static/PlayfairDisplay-Bold.ttf");
    if(bold.texture.id==0)
    {
        bold=loadFontFile(fonts+sep+"DejaVuSans-Bold.ttf");
    }
}

void releaseDrawing()
{
    if(regular.texture.id!=0)
    {
        UnloadFont(regular);
    }
    if(bold.texture.id!=0)
    {
        UnloadFont(bold);
    }
    regular=Font{};
    bold=Font{};
}

int textWidth(const char* text, int size)
{
    Font font=fontFor(size);
    if(font.texture.id!=0)
    {
        float w=MeasureTextEx(font, text, static_cast<float>(size), spacing).x;
        int iw=static_cast<int>(w);
        if(static_cast<float>(iw)<w)
        {
            iw++;
        }
        return iw;
    }
    return MeasureText(text, size);
}

void drawText(const char* text, int x, int y, int size, Color color)
{
    Font font=fontFor(size);
    if(font.texture.id!=0)
    {
        Vector2 pos={static_cast<float>(x), static_cast<float>(y)};
        DrawTextEx(font, text, pos, static_cast<float>(size), spacing, color);
    }
    else
    {
        DrawText(text, x, y, size, color);
    }
}

void label(const std::string& text, Rectangle bounds, int size, Tone tone)
{
    std::string line=text;
    std::size_t at=line.find_first_of("\r\n");
    if(at!=std::string::npos)
    {
        line.erase(at);
    }
    if(static_cast<float>(textWidth(line.c_str(), size))>bounds.width)
    {
        int dots=textWidth("...", size);
        while(!line.empty() && static_cast<float>(textWidth(line.c_str(), size)+dots)>bounds.width)
        {
            std::size_t idx=line.size()-1;
            while(idx>0 && (static_cast<unsigned char>(line[idx]) & 0xc0)==0x80)
            {
                idx--;
            }
            line.erase(idx);
        }
        line+="...";
    }
    if(bounds.width>=16)
    {
        drawLine(line, bounds, size, tone);
    }
}

float paragraph(const std::string& text, Rectangle bounds, int size, Tone tone, bool draw)
{
    float lineHeight=static_cast<float>(size+6);
    float y=bounds.y;
    std::size_t pos=0;
    while(pos<=text.size())
    {
        std::size_t end=text.find('\n', pos);
        if(end==std::string::npos)
        {
            end=text.size();
        }
        std::string block=text.substr(pos, end-pos);
        std::string line="";
        std::size_t i=0;
        while(i<block.size())
        {
            while(i<block.size() && (block[i]==' ' || block[i]=='\t' || block[i]=='\r'))
            {
                i++;
            }
            if(i>=block.size())
            {
                break;
            }
            std::size_t start=i;
            while(i<block.size() && block[i]!=' ' && block[i]!='\t' && block[i]!='\r')
            {
                i++;
            }
            std::string word=block.substr(start, i-start);
            std::string combined=line.empty() ? word : (line+" "+word);
            if(static_cast<float>(textWidth(combined.c_str(), size))<=bounds.width)
            {
                line=combined;
                continue;
            }
            if(!line.empty())
            {
                if(draw && y+static_cast<float>(size)<=bounds.y+bounds.height)
                {
                    Rectangle r={bounds.x, y, bounds.width, lineHeight};
                    label(line, r, size, tone);
                }
                y+=lineHeight;
                line.clear();
            }
            for(std::size_t gStart=0;gStart<word.size();)
            {
                std::size_t gEnd=gStart+1;
                while(gEnd<word.size() && (static_cast<unsigned char>(word[gEnd]) & 0xc0)==0x80)
                {
                    gEnd++;
                }
                std::string glyph=word.substr(gStart, gEnd-gStart);
                if(!line.empty() && static_cast<float>(textWidth((line+glyph).c_str(), size))>bounds.width)
                {
                    if(draw && y+static_cast<float>(size)<=bounds.y+bounds.height)
                    {
                        Rectangle r={bounds.x, y, bounds.width, lineHeight};
                        label(line, r, size, tone);
                    }
                    y+=lineHeight;
                    line.clear();
                }
                line+=glyph;
                gStart=gEnd;
            }
        }
        if(draw && y+static_cast<float>(size)<=bounds.y+bounds.height)
        {
            Rectangle r={bounds.x, y, bounds.width, lineHeight};
            label(line, r, size, tone);
        }
        y+=lineHeight;
        if(end==text.size())
        {
            break;
        }
        pos=end+1;
    }
    return y-bounds.y;
}

void card(Rectangle bounds, Tone fill, Tone outline)
{
    DrawRectangleRounded(bounds, .24f, 10, paint(fill));
    DrawRectangleRoundedLinesEx(bounds, .24f, 10, 1.f, paint(outline));
}
