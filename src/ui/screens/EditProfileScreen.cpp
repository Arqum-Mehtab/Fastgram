#include "EditProfileScreen.h"
#include "ScreenManager.h"
#include "ImagePickerScreen.h"
#include "ui/widgets/Avatar.h"

EditProfileScreen::EditProfileScreen(UiContext& context)
    : ScrollScreen(context, "Edit profile")
{
    const Account& current=ui_.data.users.require(ui_.me());
    display_=current.display();
    bio_=current.bio();
    avatar_=current.avatar();
    private_=current.isPrivate();
}

bool EditProfileScreen::onPickAvatar(const std::string& file, void* context)
{
    EditProfileScreen* self=static_cast<EditProfileScreen*>(context);
    return self->ui_.perform([&]() { self->editor_.open(file); }, "", false);
}

void EditProfileScreen::render(Page& page, ScreenManager& screens)
{
    page.heading("Edit profile");
    page.field(display_, "Display name", 48);
    page.field(bio_, "Bio", 240);
    if(page.toggle("Private account", private_))
    {
        private_=!private_;
    }
    const Account& profile=ui_.data.users.require(ui_.me());
    Rectangle avatar=page.row(70);
    Rectangle photo={avatar.x, avatar.y, 64, 64};
    Avatar(photo, display_).draw();
    if(!avatar_.empty())
    {
        ui_.images.draw(ImageFolder::Avatars, avatar_, photo);
    }
    Rectangle lbl={avatar.x+79, avatar.y+23, avatar.width-80, 24};
    label("Profile photo", lbl, 17, page.palette.text);
    if(!ui_.blockInput)
    {
        for(int i=0;i<ui_.dropped.size();i++)
        {
            onPickAvatar(ui_.dropped[i], this);
        }
    }
    Rectangle row=page.row(37);
    if(page.button(Page::part(row, 0, 2), "Choose photo"))
    {
        screens.push(new ImagePickerScreen(ui_, onPickAvatar, this));
    }
    if((!avatar_.empty() || editor_.loaded()) && page.button(Page::part(row, 1, 2), "Remove photo"))
    {
        avatar_.clear();
        editor_.clear();
    }
    if(editor_.loaded())
    {
        editor_.draw(page);
    }
    if(page.button("Save profile", true) &&
        ui_.perform([this, &profile]() {
            std::string photoKey=editor_.loaded() ? ui_.images.save(ImageFolder::Avatars, editor_.render(128)) : avatar_;
            ui_.data.users.edit(profile.id(), display_, bio_, photoKey, private_);
        }, "Profile updated."))
    {
        screens.back();
    }
}
