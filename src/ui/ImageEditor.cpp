#include "ImageEditor.h"
#include "ui/widgets/Slider.h"

ImageEditor::~ImageEditor()
{
    clear();
}

ImageEditor::ImageEditor(ImageEditor&& source) noexcept
{
    source_=source.source_;
    source.source_=OwnedImage();
    preview_=source.preview_;
    source.preview_=Texture2D{};
    name_=source.name_;
    source.name_.clear();
    x_=source.x_;
    y_=source.y_;
    size_=source.size_;
    for(int i=0;i<4;i++)
    {
        strengths_[i]=source.strengths_[i];
    }
    stale_=source.stale_;
}

ImageEditor& ImageEditor::operator=(ImageEditor&& source) noexcept
{
    if(this==&source)
    {
        return *this;
    }
    clear();
    source_=source.source_;
    source.source_=OwnedImage();
    preview_=source.preview_;
    source.preview_=Texture2D{};
    name_=source.name_;
    source.name_.clear();
    x_=source.x_;
    y_=source.y_;
    size_=source.size_;
    for(int i=0;i<4;i++)
    {
        strengths_[i]=source.strengths_[i];
    }
    stale_=source.stale_;
    return *this;
}

void ImageEditor::open(const std::string& file)
{
    OwnedImage source=ImageStore::load(file);
    clear();
    source_=source;
    std::size_t slash=file.find_last_of("/\\");
    name_=slash==std::string::npos ? file : file.substr(slash+1);
}

void ImageEditor::clear()
{
    if(preview_.id!=0 && IsWindowReady())
    {
        UnloadTexture(preview_);
    }
    preview_=Texture2D{};
    source_=OwnedImage();
    name_.clear();
    x_=.5f;
    y_=.5f;
    size_=1;
    for(int i=0;i<4;i++)
    {
        strengths_[i]=0.f;
    }
    stale_=true;
}

OwnedImage ImageEditor::render(int maxSide) const
{
    OwnedImage final=ImageStore::square(source_, x_, y_, size_, maxSide);
    for(int i=0;i<4;i++)
    {
        ImageFilter(static_cast<FilterKind>(i), strengths_[i])(final);
    }
    return final;
}

static bool drawEditorSlider(Page& page, const char* title, float& value, float low, float high)
{
    Rectangle row=page.row(30, 3);
    Rectangle lbl={row.x, row.y+7, 118, 25};
    label(title, lbl, 14, page.palette.text);
    Rectangle track={row.x+120, row.y, row.width-120, row.height};
    Slider control(track, value, low, high);
    control.allowInput(page.interactive(track));
    control.draw();
    return control.adjust(value);
}

void ImageEditor::draw(Page& page)
{
    if(!loaded())
    {
        return;
    }
    if(stale_)
    {
        if(preview_.id!=0)
        {
            UnloadTexture(preview_);
        }
        preview_=LoadTextureFromImage(render(480).get());
        if(preview_.id!=0)
        {
            SetTextureFilter(preview_, TEXTURE_FILTER_BILINEAR);
        }
        stale_=false;
    }
    Rectangle box=page.region(0);
    float side=box.width<240.f ? box.width : 240.f;
    box=page.row(side);
    float x=box.x+(box.width-side)/2;
    if(preview_.id!=0)
    {
        Rectangle src={0, 0, static_cast<float>(preview_.width), static_cast<float>(preview_.height)};
        Rectangle dst={x, box.y, side, side};
        DrawTexturePro(preview_, src, dst, {}, 0, WHITE);
    }
    page.text(filename(), 13);
    if(drawEditorSlider(page, "Crop scale", size_, .2f, 1))
    {
        stale_=true;
    }
    if(drawEditorSlider(page, "Crop horizontal", x_, 0, 1))
    {
        stale_=true;
    }
    if(drawEditorSlider(page, "Crop vertical", y_, 0, 1))
    {
        stale_=true;
    }
    if(drawEditorSlider(page, "Grayscale", strengths_[0], 0, 1))
    {
        stale_=true;
    }
    if(drawEditorSlider(page, "Brightness", strengths_[1], -1, 1))
    {
        stale_=true;
    }
    if(drawEditorSlider(page, "Contrast", strengths_[2], -1, 1))
    {
        stale_=true;
    }
    if(drawEditorSlider(page, "Blur", strengths_[3], 0, 1))
    {
        stale_=true;
    }
    if(page.button("Reset crop and filters"))
    {
        x_=.5f;
        y_=.5f;
        size_=1;
        for(int i=0;i<4;i++)
        {
            strengths_[i]=0.f;
        }
        stale_=true;
    }
}
