#include "NewPostScreen.h"
#include "HomeScreen.h"
#include "ScreenManager.h"
#include "ImagePickerScreen.h"
#include "core/Error.h"
#include "core/TextParser.h"

NewPostScreen::NewPostScreen(UiContext& context, Id group, PostType type)
    : ScrollScreen(context, "New post"), type_(type), group_(group)
{
}

NewPostScreen::~NewPostScreen()
{
    clearPictures();
}

void NewPostScreen::clearPictures()
{
    for(int i=0;i<pictures_.size();i++)
    {
        delete pictures_[i];
    }
    pictures_.clear();
}

bool NewPostScreen::onChooseImage(const std::string& file, void* context)
{
    return static_cast<NewPostScreen*>(context)->choose(file);
}

bool NewPostScreen::choose(const std::string& file)
{
    return ui_.perform([&]() {
        int maxCount=type_==PostType::Carousel ? 5 : 1;
        if(type_!=PostType::Carousel && type_!=PostType::Photo)
        {
            throw RuleError("Select Photo or Carousel first.");
        }
        if(pictures_.size()>=maxCount)
        {
            throw RuleError("Remove an image before adding another.");
        }
        ImageEditor* image=new ImageEditor();
        try
        {
            image->open(file);
        }
        catch(...)
        {
            delete image;
            throw;
        }
        pictures_.push_back(image);
        selected_=pictures_.size()-1;
    }, "", false);
}

void NewPostScreen::publish(ScreenManager& screens)
{
    if(!ui_.perform([&]() {
        PostDraft draft;
        draft.type=type_;
        draft.caption=caption_;
        draft.title=title_;
        draft.place=place_;
        draft.group=group_;
        draft.found=found_;
        if(type_==PostType::Poll)
        {
            for(int i=0;i<4;i++)
            {
                if(!options_[i].empty())
                {
                    draft.options.push_back(options_[i]);
                }
            }
        }
        if(type_==PostType::Photo || type_==PostType::Carousel)
        {
            if(pictures_.empty() || (type_==PostType::Carousel && pictures_.size()<2))
            {
                throw RuleError(type_==PostType::Photo ? "Add an image." : "Add at least two images.");
            }
            int amount=type_==PostType::Photo ? 1 : pictures_.size();
            for(int index=0;index<amount;index++)
            {
                draft.images.push_back(ui_.images.save(ImageFolder::Posts, pictures_[index]->render(1080)));
            }
        }
        ui_.data.posts.create(ui_.me(), draft);
    }, "Post published."))
    {
        return;
    }
    caption_.clear();
    title_.clear();
    place_.clear();
    for(int i=0;i<4;i++)
    {
        options_[i].clear();
    }
    clearPictures();
    selected_=0;
    scroll_.reset();
    if(group_!=0)
    {
        screens.back();
    }
    else
    {
        screens.setTab(Tab::Home, new HomeScreen(ui_));
        screens.select(Tab::Home);
    }
}

void NewPostScreen::render(Page& page, ScreenManager& screens)
{
    page.heading(group_!=0 ? "New study group post" : "Create a post");
    page.text(group_!=0 ? "Only members of this group can read your post." : "Share something with your campus community.");
    PostType types[6]={PostType::Text, PostType::Photo, PostType::Carousel, PostType::Poll, PostType::LostFound, PostType::Notice};
    const char* names[6]={"Text", "Photo", "Carousel", "Poll", "Lost / found", "Notice"};
    bool allowNotice=group_==0 && ui_.data.users.require(ui_.me()).canNotice();
    Rectangle line=page.row(36);
    for(int i=0;i<3;i++)
    {
        if(page.button(Page::part(line, i, 3), names[i], type_==types[i]))
        {
            type_=types[i];
        }
    }
    Rectangle lower=page.row(36, 19);
    int count=group_!=0 ? 1 : (allowNotice ? 3 : 2);
    for(int i=0;i<count;i++)
    {
        if(page.button(Page::part(lower, i, count), names[i+3], type_==types[i+3]))
        {
            type_=types[i+3];
        }
    }
    page.field(caption_, type_==PostType::Poll ? "Question" : "Caption", 200);
    page.text(std::to_string(textLength(caption_))+" / 200", 13);
    if(type_==PostType::Poll)
    {
        for(int i=0;i<4;i++)
        {
            std::string title="Option "+std::to_string(i+1)+(i>=2 ? " (optional)" : "");
            page.field(options_[i], title, 64);
        }
    }
    if(type_==PostType::LostFound)
    {
        page.field(title_, "Item", 64);
        page.field(place_, "Place", 64);
        if(page.toggle("This is a found item", found_))
        {
            found_=!found_;
        }
    }
    if(type_==PostType::Photo || type_==PostType::Carousel)
    {
        if(!ui_.blockInput)
        {
            for(int i=0;i<ui_.dropped.size();i++)
            {
                choose(ui_.dropped[i]);
            }
        }
        if(page.button("Browse images"))
        {
            screens.push(new ImagePickerScreen(ui_, onChooseImage, this));
        }
        page.text("You can also drop an image onto this window.", 14);
        if(!pictures_.empty())
        {
            int countPictures=type_==PostType::Photo ? 1 : pictures_.size();
            if(selected_>=countPictures)
            {
                selected_=countPictures-1;
            }
            if(countPictures>1)
            {
                Rectangle strip=page.row(34);
                for(int i=0;i<countPictures;i++)
                {
                    if(page.button(Page::part(strip, i, countPictures), std::to_string(i+1), i==selected_))
                    {
                        selected_=i;
                    }
                }
            }
            pictures_[selected_]->draw(page);
            if(page.button("Remove selected image"))
            {
                delete pictures_[selected_];
                pictures_.eraseAt(selected_);
                selected_=0;
            }
        }
    }
    if(page.button("Publish", true))
    {
        publish(screens);
    }
}
