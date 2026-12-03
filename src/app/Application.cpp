#include "Application.h"
#include "core/Error.h"
#include "ui/Draw.h"
#include "ui/Icon.h"
#include "ui/screens/CampusScreen.h"
#include "ui/screens/ChatsScreen.h"
#include "ui/screens/ExploreScreen.h"
#include "ui/screens/HomeScreen.h"
#include "ui/screens/LoginScreen.h"
#include "ui/screens/ProfileScreen.h"
#include "ui/screens/NewPostScreen.h"
#include "ui/screens/NotificationsScreen.h"
#include "ui/screens/SocietyScreen.h"
#include "ui/widgets/Button.h"
#include <fstream>
#include <iostream>

static std::string joinPath(const std::string& a, const std::string& b)
{
    if(a.empty())
    {
        return b;
    }
    char last=a[a.size()-1];
    if(last=='/' || last=='\\')
    {
        return a+b;
    }
    return a+"/"+b;
}

static bool fileReadable(const std::string& path)
{
    std::ifstream f(path.c_str(), std::ios::binary);
    return f.good();
}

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

Application::Application(const std::string& data, const std::string& resources, bool demo)
    : lock_(data), data_(data), ui_(data_, resources)
{
    data_.load(demo);
    const Account* demoAccount=data_.users.named("ayesha");
    if(demoAccount!=nullptr)
    {
        ui_.demoAvailable=demoAccount->authenticates("campus26");
    }
    if(data_.seededDemo())
    {
        seedImages();
    }
    Theme::current().setDark(data_.settings.dark);
    screens_.setEntry(new LoginScreen(ui_));
    registerTabs();
}

void Application::seedImages()
{
    std::string root=joinPath(ui_.resources, "images");
    const char* postUsers[8]={"ayesha", "robotics", "arif", "fahad", "arqum", "arqum", "arqum", "fast.campus"};
    const char* postFiles[8]={
        "Library at golden hour.png",
        "Robotics lab workbench.png",
        "arif post pic.jpeg",
        "Fahad working pic.jpeg",
        "Study notes and coffee.png",
        "campuslife.png",
        "Arqum Post pic 1.jpeg",
        "fastislamabadcampus.png"
    };
    const char* postCaptions[8]={
        "The library looked especially good after class today. #campus",
        "Getting the workshop kits ready in the lab. #robotics",
        "Just chillin",
        "Just chillin",
        "who is this handsome boi?",
        "who is this handsome boi?",
        "who is this handsome boi?",
        "FAST NUCES Islamabad Campus #fast #campus"
    };
    long long baseNow=Time::now().seconds();
    long long postOffsets[8]={-300, -240, -180, -120, -80, -70, -60, 0};
    for(int i=0;i<8;i++)
    {
        std::string path=joinPath(joinPath(root, "art"), postFiles[i]);
        if(!fileReadable(path))
        {
            std::cerr<<"Demo image missing: "<<path<<std::endl;
            continue;
        }
        const Account* ownerPtr=data_.users.named(postUsers[i]);
        if(ownerPtr==nullptr)
        {
            continue;
        }
        OwnedImage original=ImageStore::load(path);
        PostDraft draft;
        draft.type=PostType::Photo;
        draft.caption=postCaptions[i];
        draft.images.push_back(ui_.images.save(ImageFolder::Posts, ImageStore::square(original, .5f, .5f, 1, 1080)));
        data_.posts.create(ownerPtr->id(), draft, Time(baseNow+postOffsets[i]));
    }
    const char* avatarUsers[3]={"ayesha", "hamza.k", "robotics"};
    const char* avatarFiles[3]={"ayesha.png", "hamza.png", "robotics.png"};
    for(int i=0;i<3;i++)
    {
        std::string path=joinPath(joinPath(root, "avatars"), avatarFiles[i]);
        if(!fileReadable(path))
        {
            continue;
        }
        const Account& user=*data_.users.named(avatarUsers[i]);
        std::string picture=ui_.images.save(ImageFolder::Avatars, ImageStore::load(path));
        data_.users.edit(user.id(), user.display(), user.bio(), picture, user.isPrivate());
    }
    data_.save();
}

void Application::registerTabs()
{
    screens_.setTab(Tab::Home, new HomeScreen(ui_));
    screens_.setTab(Tab::Create, new NewPostScreen(ui_));
    screens_.setTab(Tab::Explore, new ExploreScreen(ui_));
    screens_.setTab(Tab::Notifications, new NotificationsScreen(ui_));
    const Account* active=data_.users.get(ui_.me());
    if(active!=nullptr && active->type()==AccountType::Society)
    {
        screens_.setTab(Tab::Profile, new SocietyScreen(ui_, active->id()));
    }
    else
    {
        screens_.setTab(Tab::Profile, new ProfileScreen(ui_));
    }
}

static bool drawTopLink(UiContext& ui, const Palette& p, bool modal, Icon icon, float x, const char* hint)
{
    Rectangle box={x, 13, 40, 38};
    bool hovered=!modal && CheckCollisionPointRec(GetMousePosition(), box);
    if(hovered)
    {
        SetMouseCursor(MOUSE_CURSOR_POINTING_HAND);
        ui.tooltip=hint;
    }
    card(box, hovered ? p.hover : p.input, p.border);
    Vector2 iconCenter={x+20, 32};
    drawIcon(icon, iconCenter, 22, paint(p.accent));
    return hovered && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

void Application::frame()
{
    ui_.tooltip.clear();
    ui_.keys.clear();
    for(int key=GetKeyPressed();key!=0;key=GetKeyPressed())
    {
        ui_.keys.push_back(key);
    }
    ui_.perform([this]() {
        if(data_.tick(GetTime()))
        {
            data_.save();
        }
    }, "", false);
    ui_.dropped.clear();
    if(IsFileDropped())
    {
        FilePathList incoming=LoadDroppedFiles();
        for(unsigned int i=0;i<incoming.count;i++)
        {
            ui_.dropped.push_back(incoming.paths[i]);
        }
        UnloadDroppedFiles(incoming);
    }
    bool modal=ui_.modal.visible();
    bool escape=ui_.pressed(KEY_ESCAPE);
    ui_.blockInput=modal;
    if(escape)
    {
        if(modal)
        {
            ui_.modal.close();
        }
        else
        {
            screens_.back();
        }
    }
    if(!modal && ui_.pressed(KEY_F11))
    {
        ToggleFullscreen();
    }
    if(!modal && ui_.pressed(KEY_F1))
    {
        ui_.showLayout=!ui_.showLayout;
    }
    bool control=IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL) ||
        ui_.pressed(KEY_LEFT_CONTROL) || ui_.pressed(KEY_RIGHT_CONTROL);
    if(!modal && screens_.active() && screens_.hasTab(Tab::Create) && ui_.pressed(KEY_N) && control)
    {
        screens_.select(Tab::Create);
    }
    screens_.apply();
    if(revision_!=screens_.revision())
    {
        revision_=screens_.revision();
        ui_.focus=nullptr;
        ui_.selection=nullptr;
        ui_.fields.clear();
    }
    if(previousAccount_!=ui_.me())
    {
        previousAccount_=ui_.me();
        registerTabs();
    }
    if(!modal && IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
    {
        ui_.focus=nullptr;
        ui_.selection=nullptr;
    }
    if(!modal && ui_.pressed(KEY_TAB) && !ui_.fields.empty())
    {
        int found=ui_.fields.findIndex(ui_.focus);
        int nextIdx=found==-1 ? 0 : (found+1)%ui_.fields.size();
        ui_.focus=ui_.fields[nextIdx];
        ui_.selection=nullptr;
    }
    ui_.fields.clear();
    int sw=GetScreenWidth();
    float width=static_cast<float>(sw<480 ? sw : 480);
    float height=static_cast<float>(GetScreenHeight());
    float left=(static_cast<float>(sw)-width)/2.f;
    const Palette& p=Theme::current().palette();
    bool tabs=screens_.active();
    float top=(screens_.hasDetail() || tabs) ? 64.f : 14.f;
    float bottom=tabs ? 66.f : 0.f;
    SetMouseCursor(MOUSE_CURSOR_DEFAULT);
    BeginDrawing();
    ClearBackground(paint(p.backdrop));
    Rectangle bgRect={left, 0, width, height};
    DrawRectangleRec(bgRect, paint(p.background));
    if(top>14.f)
    {
        Rectangle topRect={left, 0, width, top};
        DrawRectangleRec(topRect, paint(p.surface));
        DrawLine(static_cast<int>(left), 63, static_cast<int>(left+width), 63, paint(p.border));
        if(screens_.hasDetail())
        {
            Rectangle backRect={left+14, 12, 66, 40};
            Button back(backRect, "Back");
            back.allowInput(!modal);
            back.draw();
            if(back.clicked())
            {
                screens_.back();
            }
        }
        float titleX=screens_.hasDetail() ? 94.f : 18.f;
        Rectangle titleRect={left+titleX, 19, width-titleX-(tabs && !screens_.hasDetail() ? 118.f : 18.f), 32};
        label(screens_.hasDetail() ? screens_.current().title() : "FASTagram", titleRect, 25, p.text);
        if(tabs && !screens_.hasDetail())
        {
            if(drawTopLink(ui_, p, modal, Icon::Pin, left+width-104, "Campus board"))
            {
                screens_.push(new CampusScreen(ui_));
            }
            if(drawTopLink(ui_, p, modal, Icon::Send, left+width-55, "Messages"))
            {
                screens_.push(new ChatsScreen(ui_));
            }
        }
    }
    Rectangle contentRect={left, top, width, height-top-bottom};
    screens_.current().draw(contentRect, screens_);
    if(tabs)
    {
        Rectangle nav={left, height-bottom, width, bottom};
        DrawRectangleRec(nav, paint(p.surface));
        DrawLine(static_cast<int>(left), static_cast<int>(nav.y), static_cast<int>(left+width), static_cast<int>(nav.y), paint(p.border));
        const char* names[5]={"Home", "Explore", "New post", "Activity", "Profile"};
        const char* hints[5]={"Home feed", "Explore and search", "New post (Ctrl+N)", "Notifications", "Your profile"};
        Icon icons[5]={Icon::Home, Icon::Search, Icon::Plus, Icon::Bell, Icon::User};
        float slot=(width-16)/static_cast<float>(Tab::Count);
        for(int i=0;i<static_cast<int>(Tab::Count);i++)
        {
            Tab tab=static_cast<Tab>(i);
            Rectangle box={left+8+slot*static_cast<float>(i), nav.y+6, slot-2, 54};
            Vector2 center={box.x+box.width/2, box.y+17};
            bool selected=tab==screens_.tab();
            bool hovered=!modal && CheckCollisionPointRec(GetMousePosition(), box);
            if(selected || hovered)
            {
                DrawRectangleRounded(box, .45f, 10, paint(selected ? p.input : p.hover));
            }
            drawIcon(icons[i], center, 22, paint(selected ? p.accent : p.muted));
            int labelWidth=textWidth(names[i], 13);
            Rectangle lblRect={center.x-static_cast<float>(labelWidth)/2, box.y+34, box.width, 18};
            label(names[i], lblRect, 13, selected ? p.accent : p.muted);
            if(hovered)
            {
                SetMouseCursor(MOUSE_CURSOR_POINTING_HAND);
                ui_.tooltip=hints[i];
                if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
                {
                    screens_.select(tab);
                }
            }
        }
    }
    Rectangle toastRect={left+16, height-bottom-55, width-32, 44};
    ui_.toast.place(toastRect);
    ui_.toast.draw();
    if(!modal)
    {
        ui_.toast.update();
    }
    if(ui_.showLayout)
    {
        Rectangle area={left+5, top, width-10, height-top-bottom};
        DrawRectangleLinesEx(area, 1, paint(p.accent));
        Rectangle sizeRect={left+10, top+4, width-20, 16};
        label(std::to_string(GetScreenWidth())+" x "+std::to_string(GetScreenHeight())+" | F1 to hide",
              sizeRect, 13, p.accent);
    }
    if(lastTooltip_!=ui_.tooltip)
    {
        lastTooltip_=ui_.tooltip;
        hoverAt_=GetTime();
    }
    if(!modal && !lastTooltip_.empty() && GetTime()-hoverAt_>=.55)
    {
        Vector2 cursor=GetMousePosition();
        float tw=static_cast<float>(textWidth(lastTooltip_.c_str(), 14)+20);
        float w=tw<(width-22) ? tw : (width-22);
        Rectangle box={clampFloat(cursor.x+9, left+9, left+width-w-9),
            cursor.y<53 ? cursor.y+18 : cursor.y-39, w, 29};
        card(box, p.surface, p.border);
        Rectangle tipRect={box.x+10, box.y+7, w-18, 18};
        label(lastTooltip_, tipRect, 14, p.text);
    }
    Rectangle modalRect={0, 0, static_cast<float>(GetScreenWidth()), height};
    ui_.modal.place(modalRect);
    ui_.modal.draw();
    if(modal && !escape)
    {
        ui_.modal.update();
    }
    EndDrawing();
    screens_.apply();
}

int Application::run(bool smokeTest, bool demoView, bool capture)
{
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_VSYNC_HINT);
    InitWindow(data_.settings.width, data_.settings.height, "FASTagram");
    if(!IsWindowReady())
    {
        throw AppError("raylib could not open the FASTagram window");
    }
    SetWindowMinSize(360, 640);
    initializeDrawing(joinPath(ui_.resources, "fonts"));
    std::string appIcon=joinPath(joinPath(ui_.resources, "images"), "fastagram.png");
    if(fileReadable(appIcon))
    {
        OwnedImage pixels=ImageStore::load(appIcon);
        SetWindowIcon(pixels.get());
    }
    SetExitKey(KEY_NULL);
    SetTargetFPS(60);
    const DynamicArray<std::string>& warnings=data_.warnings();
    for(int i=0;i<warnings.size();i++)
    {
        std::cerr<<warnings[i]<<std::endl;
    }
    if(!warnings.empty())
    {
        ui_.modal.open("Data startup check", warnings.front()+
            (warnings.size()>1 ? " More details are in the console." : ""));
    }
    if(demoView)
    {
        data_.session.open(data_.users.login("ayesha", "campus26"));
        screens_.setActive(true);
    }
    for(unsigned int frameIndex=0;!WindowShouldClose() && (!smokeTest || frameIndex<4);frameIndex++)
    {
        frame();
        if(!IsWindowFullscreen() && !IsWindowMinimized())
        {
            data_.settings.width=GetScreenWidth();
            data_.settings.height=GetScreenHeight();
        }
    }
    if(capture)
    {
        TakeScreenshot(joinPath(data_.files.directory(), "smoke.png").c_str());
    }
    screens_.clear();
    ui_.images.clear();
    releaseDrawing();
    double end=GetTime();
    CloseWindow();
    data_.finish(end);
    return 0;
}
