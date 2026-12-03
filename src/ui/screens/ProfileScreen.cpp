#include "ProfileScreen.h"
#include "ChatScreen.h"
#include "EditProfileScreen.h"
#include "PeopleScreen.h"
#include "ScreenManager.h"
#include "SettingsScreen.h"
#include "ui/Navigation.h"
#include "ui/widgets/Avatar.h"

struct BlockModalContext
{
    UiContext* ui=nullptr;
    ScreenManager* screens=nullptr;
    Id me=0;
    Id target=0;
};

static BlockModalContext gBlockModalCtx;

static void onConfirmBlock(void* ctx)
{
    BlockModalContext* c=static_cast<BlockModalContext*>(ctx);
    if(c->ui->perform([=]() { c->ui->data.users.toggle(c->me, c->target, Relation::Block); }, "Account blocked."))
    {
        c->screens->back();
    }
}

ProfileScreen::ProfileScreen(UiContext& context, Id profile, const std::string& title)
    : ScrollScreen(context, title), profile_(profile)
{
}

void ProfileScreen::render(Page& page, ScreenManager& screens)
{
    Id me=ui_.me();
    Id id=profile_!=0 ? profile_ : me;
    Workspace& data=ui_.data;
    if(!data.users.visible(me, id, false))
    {
        page.text("This profile is unavailable.");
        return;
    }
    const Account& user=data.users.require(id);
    bool visible=data.users.visible(me, id, true);
    Rectangle header=page.row(76, 14);
    Rectangle avatar={header.x, header.y, 68, 68};
    Avatar(avatar, user.display()).draw();
    if(!user.avatar().empty())
    {
        ui_.images.draw(ImageFolder::Avatars, user.avatar(), avatar);
    }
    Rectangle nameRect={header.x+82, header.y+6, header.width-82, 32};
    label(user.display(), nameRect, 27, page.palette.text);
    Rectangle roleRect={header.x+82, header.y+41, header.width-82, 22};
    label("@"+user.username()+"   /   "+user.role(), roleRect, 15, page.palette.muted);
    Rectangle actions=page.row(41, 11);
    if(me==id)
    {
        if(page.button(Page::part(actions, 0, 2), "Edit profile", true))
        {
            screens.push(new EditProfileScreen(ui_));
        }
        if(page.button(Page::part(actions, 1, 2), "Settings"))
        {
            screens.push(new SettingsScreen(ui_));
        }
    }
    else
    {
        const char* follow=data.users.has(me, id, Relation::Follow) ? "Unfollow" :
            (data.users.has(me, id, Relation::Pending) ? "Cancel request" : (user.isPrivate() ? "Request follow" : "Follow"));
        if(page.button(Page::part(actions, 0, 2), follow, true))
        {
            ui_.perform([&]() { data.users.follow(me, id); });
        }
        if(page.button(Page::part(actions, 1, 2), "Message"))
        {
            screens.push(new ChatScreen(ui_, id));
        }
        if(page.button(showOptions_ ? "Hide profile options" : "Profile options"))
        {
            showOptions_=!showOptions_;
        }
        if(showOptions_)
        {
            Rectangle options=page.row(37);
            bool mute=data.users.has(me, id, Relation::Mute);
            bool restrict=data.users.has(me, id, Relation::Restrict);
            if(page.button(Page::part(options, 0, 3), mute ? "Unmute" : "Mute"))
            {
                ui_.perform([&]() { data.users.toggle(me, id, Relation::Mute); }, mute ? "Posts unmuted." : "Posts muted.");
            }
            if(page.button(Page::part(options, 1, 3), restrict ? "Unrestrict" : "Restrict"))
            {
                ui_.perform([&]() { data.users.toggle(me, id, Relation::Restrict); }, restrict ? "Restriction removed." : "Account restricted.");
            }
            if(page.button(Page::part(options, 2, 3), "Block"))
            {
                gBlockModalCtx.ui=&ui_;
                gBlockModalCtx.screens=&screens;
                gBlockModalCtx.me=me;
                gBlockModalCtx.target=id;
                ui_.modal.open("Block this account?", "The follow relationship will end and this profile, its posts, messages "
                    "and notifications will be hidden for both accounts.", onConfirmBlock, &gBlockModalCtx);
            }
        }
    }
    if(!visible)
    {
        page.space(10);
        page.heading("Private account", 21);
        page.text("Only approved followers can see this profile's posts.");
        return;
    }
    if(!user.bio().empty())
    {
        page.text(user.bio(), 17, false);
        textLinks(page, screens, user.bio());
    }
    DynamicArray<const Post*> posts=data.posts.profile(me, id);
    DynamicArray<Id> followersRaw=data.users.connected(id, true);
    DynamicArray<Id> followers;
    for(int i=0;i<followersRaw.size();i++)
    {
        if(data.users.visible(me, followersRaw[i], false))
        {
            followers.push_back(followersRaw[i]);
        }
    }
    DynamicArray<Id> followingRaw=data.users.connected(id, false);
    DynamicArray<Id> following;
    for(int i=0;i<followingRaw.size();i++)
    {
        if(data.users.visible(me, followingRaw[i], false))
        {
            following.push_back(followingRaw[i]);
        }
    }
    Rectangle count=page.row(35, 16);
    Rectangle postBox=Page::part(count, 0, 3);
    Rectangle postLbl={postBox.x+5, postBox.y+10, postBox.width-5, 20};
    label(std::to_string(posts.size())+" posts", postLbl, 15, page.palette.text);
    if(page.button(Page::part(count, 1, 3), std::to_string(followers.size())+" followers"))
    {
        screens.push(new PeopleScreen(ui_, "Followers", followers));
    }
    if(page.button(Page::part(count, 2, 3), std::to_string(following.size())+" following"))
    {
        screens.push(new PeopleScreen(ui_, "Following", following));
    }
    int streak=data.groups.streak(id).current();
    if(streak>0)
    {
        page.text(std::to_string(streak)+"-day posting streak", 14);
    }
    DynamicArray<std::string> badgeList=data.groups.badges(id);
    for(int i=0;i<badgeList.size();i++)
    {
        page.text("Badge  /  "+badgeList[i], 14);
    }
    extras(page, screens, id);
    Rectangle tabs=page.row(36, 12);
    if(page.button(Page::part(tabs, 0, 2), "Posts", !photos_))
    {
        photos_=false;
    }
    if(page.button(Page::part(tabs, 1, 2), "Photo grid", photos_))
    {
        photos_=true;
    }
    if(!photos_)
    {
        if(posts.empty())
        {
            page.text("No posts yet.");
        }
        for(int i=0;i<posts.size();i++)
        {
            cards_.draw(page, screens, *posts[i]);
        }
        return;
    }
    DynamicArray<const Post*> images;
    for(int i=0;i<posts.size();i++)
    {
        if(!posts[i]->images().empty())
        {
            images.push_back(posts[i]);
        }
    }
    if(images.empty())
    {
        page.text("No photos yet.");
    }
    float width=Page::part(page.region(0), 0, 3).width;
    for(int i=0;i<images.size();i+=3)
    {
        Rectangle line=page.row(width, 6);
        int n=images.size()-i;
        if(n>3)
        {
            n=3;
        }
        for(int j=0;j<n;j++)
        {
            cards_.tile(page, screens, Page::part(line, j, 3), *images[i+j]);
        }
    }
}
