#include "app/Application.h"
#include "core/DynamicArray.h"
#include "core/Error.h"
#include <cstdio>
#include <ctime>
#include <fstream>
#include <iostream>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#define NOGDI
#define NOUSER
#include <windows.h>
#endif

void dropTestImage(void* window, const std::string& path);

struct GuiLabel
{
    std::string text="";
    Vector2 position{};
    Rectangle clip{};
};

enum class GuiAction
{
    Click,
    Expect,
    Type,
    Key,
    Drop,
    VerifyPhoto,
    SelectDot,
    VerifyDot
};

struct GuiStep
{
    GuiAction action=GuiAction::Click;
    std::string text="";
    int dx=0;
    int dy=0;
};

static DynamicArray<GuiLabel> gLabels;
static DynamicArray<GuiStep> gSteps;
static DynamicArray<int> gCharacters;
static Rectangle gClip{};
static bool gRelease=true;
static int gHeldKey=0;
static int gAttempts=0;
static int gLastClickY=-10000;
static int gStableFrames=0;
static std::string gDataPath="";
static std::string gExternalImage="";
static DynamicArray<char> gOriginalBytes;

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

static void removeTree(const std::string& dir)
{
#ifdef _WIN32
    WIN32_FIND_DATAA data{};
    HANDLE handle=FindFirstFileA(joinPath(dir, "*").c_str(), &data);
    if(handle!=INVALID_HANDLE_VALUE)
    {
        do
        {
            std::string name=data.cFileName;
            if(name=="." || name=="..")
            {
                continue;
            }
            std::string full=joinPath(dir, name);
            if((data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)!=0)
            {
                removeTree(full);
            }
            else
            {
                std::remove(full.c_str());
            }
        }
        while(FindNextFileA(handle, &data)!=0);
        FindClose(handle);
    }
    RemoveDirectoryA(dir.c_str());
#endif
}

static DynamicArray<char> readBytes(const std::string& path)
{
    std::ifstream file(path.c_str(), std::ios::binary | std::ios::ate);
    if(!file)
    {
        throw AppError("Missing test image");
    }
    std::streampos len=file.tellg();
    DynamicArray<char> result;
    if(len>0)
    {
        result.resize(static_cast<int>(len));
        file.seekg(0);
        file.read(result.begin(), static_cast<std::streamsize>(len));
    }
    return result;
}

static bool sameBytes(const DynamicArray<char>& a, const DynamicArray<char>& b)
{
    if(a.size()!=b.size())
    {
        return false;
    }
    for(int i=0;i<a.size();i++)
    {
        if(a[i]!=b[i])
        {
            return false;
        }
    }
    return true;
}

static void verifyEditedPhoto()
{
    Workspace saved(gDataPath);
    saved.load(false);
    const Account* author=saved.users.named("screen.test");
    if(author==nullptr || !sameBytes(readBytes(gExternalImage), gOriginalBytes))
    {
        throw AppError("Source image changed");
    }
    DynamicArray<const Post*> list=saved.posts.profile(author->id(), author->id());
    for(int i=0;i<list.size();i++)
    {
        const Post* p=list[i];
        if(p->caption()!="Square picture" || p->images().size()!=1)
        {
            continue;
        }
        std::string imgPath=joinPath(joinPath(joinPath(gDataPath, "images"), "posts"), p->images().front());
        OwnedImage image=ImageStore::load(imgPath);
        Color center=GetImageColor(image.get(), image.get().width/2, image.get().height/2);
        if(image.get().width!=image.get().height || center.b<=center.r)
        {
            throw AppError("Crop did not select the blue edge of the image");
        }
        return;
    }
    throw AppError("Published test photo is missing");
}

static void button(const std::string& text, int dx=2, int dy=6)
{
    GuiStep s;
    s.action=GuiAction::Click;
    s.text=text;
    s.dx=dx;
    s.dy=dy;
    gSteps.push_back(s);
}

static void expect(const std::string& text)
{
    GuiStep s;
    s.action=GuiAction::Expect;
    s.text=text;
    gSteps.push_back(s);
}

static void typeText(const std::string& text)
{
    GuiStep s;
    s.action=GuiAction::Type;
    s.text=text;
    gSteps.push_back(s);
}

static void field(const std::string& lbl, const std::string& value)
{
    button(lbl, 20, 40);
    typeText(value);
}

static void login(const std::string& username, const std::string& password)
{
    field("Username", username);
    field("Password", password);
    button("Sign in");
    expect("Newest");
}

static void settings()
{
    button("Profile");
    button("Settings");
    expect("Appearance");
}

static void pushAction(GuiAction act, const std::string& text="", int dx=0, int dy=0)
{
    GuiStep s;
    s.action=act;
    s.text=text;
    s.dx=dx;
    s.dy=dy;
    gSteps.push_back(s);
}

static void workflows()
{
    button("Sign in");
    expect("Username");
    button("Create a student account");
    field("Username", "screen.test");
    field("Display name", "Screen Tester");
    field("Roll number (i26-1234)", "i26-9666");
    field("Password (8+ characters)", "testpass1");
    button("Create account");
    expect("Sign in");
    login("screen.test", "testpass1");
    settings();
    button("Sign in to another account");
    login("ayesha", "campus26");
    settings();
    button("Switch to @screen.test");
    button("Profile");
    expect("Screen Tester");
    button("Edit profile");
    field("Bio", "Testing the profile editor");
    button("Choose photo");
    button("Study notes and coffee");
    button("Save profile");
    expect("Testing the profile editor");
    button("New post");
    field("Caption", "Meeting @ayesha #screen");
    button("Publish");
    expect("Meeting @ayesha #screen");
    button("@ayesha");
    expect("Ayesha Rehman");
    button("Follow");
    expect("1 followers");
    button("1 followers");
    field("Search people", "tester");
    button("Screen Tester");
    button("1 following");
    field("Search people", "ayesha");
    button("Ayesha Rehman");
    button("Unfollow");
    expect("0 followers");
    button("Home");
    button("Comments 0");
    field("Write a comment", "Root test comment");
    button("Add comment");
    expect("Root test comment");
    button("Reply");
    field("Write a reply", "Nested test reply");
    button("Send reply");
    expect("Nested test reply");
    button("Collapse replies");
    expect("Show replies");
    button("Show replies");
    expect("Nested test reply");
    button("Back");
    button("New post");
    button("Photo");
    field("Caption", "Square picture");
    pushAction(GuiAction::Drop);
    expect("outside.png");
    button("Crop scale", 175);
    button("Crop horizontal", 431);
    button("Remove selected image");
    pushAction(GuiAction::Drop);
    expect("outside.png");
    button("Crop scale", 175);
    button("Crop horizontal", 431);
    button("Publish");
    expect("Newest");
    expect("Square picture");
    pushAction(GuiAction::VerifyPhoto);
    button("Square picture");
    expect("0 comments");
    button("Like  0");
    expect("Liked  1");
    button("Back");
    button("New post");
    button("Carousel");
    field("Caption", "Five campus pictures");
    const char* images[3]={"Library at golden hour", "Robotics lab workbench", "Study notes and coffee"};
    for(int i=0;i<5;i++)
    {
        button("Browse images");
        button(images[i%3]);
    }
    button("Browse images");
    button(images[0]);
    expect("Remove an image before adding another.");
    button("Back");
    button("Publish");
    expect("Five campus pictures");
    button(">");
    pushAction(GuiAction::VerifyDot, ">", 1);
    button("<");
    pushAction(GuiAction::VerifyDot, ">", 0);
    pushAction(GuiAction::SelectDot, ">", 4);
    pushAction(GuiAction::VerifyDot, ">", 4);
    button("New post");
    button("Poll");
    field("Question", "Pick a room");
    field("Option 1", "Lab A");
    field("Option 2", "Lab B");
    button("Publish");
    expect("Pick a room");
    button("New post");
    button("Lost / found");
    field("Item", "Test notebook");
    field("Place", "Room 6");
    button("Publish");
    expect("Test notebook");
    settings();
    button("Sign in to another account");
    login("prof.sara", "campus26");
    button("New post");
    button("Notice");
    field("Caption", "Faculty test notice");
    button("Publish");
    expect("Faculty test notice");
    settings();
    button("Switch to @screen.test");
    settings();
    button("Delete account");
    expect("Delete account?");
    button("Cancel");
    expect("Appearance");
    button("Log out");
    expect("Sign in");
    login("screen.test", "testpass1");
    settings();
    button("Delete account");
    button("Confirm");
    expect("Sign in");
}

enum RayInput
{
    KeyUp=1,
    KeyDown=2,
    MouseUp=5,
    MouseDown=6,
    MousePosition=7,
    MouseWheel=8
};

static void sendInput(RayInput event, int a=0, int b=0)
{
    AutomationEvent ev{};
    ev.frame=0;
    ev.type=static_cast<unsigned int>(event);
    ev.params[0]=a;
    ev.params[1]=b;
    PlayAutomationEvent(ev);
}

static void advance()
{
    if(gRelease)
    {
        sendInput(MouseUp);
        if(gHeldKey!=0)
        {
            sendInput(KeyUp, gHeldKey);
        }
        gHeldKey=0;
        gRelease=false;
        return;
    }
    const GuiStep& step=gSteps.front();
    gAttempts++;
    if(gAttempts>600)
    {
        std::string diagnostic="";
        for(int i=0;i<gLabels.size();i++)
        {
            diagnostic+=" ["+gLabels[i].text+"]";
        }
        throw AppError("GUI did not reach '"+step.text+"'. Screen:"+diagnostic);
    }
    if(step.action==GuiAction::Drop)
    {
        dropTestImage(GetWindowHandle(), gExternalImage);
    }
    else if(step.action==GuiAction::VerifyPhoto)
    {
        verifyEditedPhoto();
    }
    else if(step.action==GuiAction::Type)
    {
        gCharacters.clear();
        for(int i=0;i<static_cast<int>(step.text.size());i++)
        {
            gCharacters.push_back(static_cast<unsigned char>(step.text[i]));
        }
    }
    else if(step.action==GuiAction::Key)
    {
        gHeldKey=step.dx;
        sendInput(KeyDown, gHeldKey);
    }
    else
    {
        int found=-1;
        for(int i=gLabels.size()-1;i>=0;i--)
        {
            if(gLabels[i].text==step.text)
            {
                found=i;
                break;
            }
        }
        if(found==-1)
        {
            return;
        }
        const GuiLabel& hitLabel=gLabels[found];
        if(step.action==GuiAction::VerifyDot || step.action==GuiAction::SelectDot)
        {
            int x=GetScreenWidth()/2+(step.dx-2)*12;
            int y=static_cast<int>(hitLabel.position.y)+8;
            if(step.action==GuiAction::SelectDot)
            {
                sendInput(MousePosition, x, y);
                sendInput(MouseDown);
            }
            else
            {
                gStableFrames++;
                if(gStableFrames<2)
                {
                    return;
                }
                OwnedImage frame(LoadImageFromScreen());
                Color exp=paint(Theme::current().palette().accent);
                if(ColorToInt(GetImageColor(frame.get(), x, y))!=ColorToInt(exp))
                {
                    throw AppError("Carousel selection marker did not follow the arrow or dot");
                }
            }
        }
        else if(step.action==GuiAction::Click)
        {
            int x=static_cast<int>(hitLabel.position.x)+step.dx;
            int y=static_cast<int>(hitLabel.position.y)+step.dy;
            if(hitLabel.clip.height>0 && (y<hitLabel.clip.y+3 || y>hitLabel.clip.y+hitLabel.clip.height-5))
            {
                if(gAttempts%8==1)
                {
                    sendInput(MousePosition, static_cast<int>(hitLabel.clip.x+hitLabel.clip.width/2),
                              static_cast<int>(hitLabel.clip.y+hitLabel.clip.height/2));
                    sendInput(MouseWheel, 0, y<hitLabel.clip.y+3 ? 2 : -2);
                }
                return;
            }
            if(hitLabel.clip.height>0 && y>=hitLabel.clip.y+hitLabel.clip.height-57)
            {
                bool toast=false;
                for(int i=0;i<gLabels.size();i++)
                {
                    if(gLabels[i].clip.height==0 && gLabels[i].position.y>=hitLabel.clip.y+hitLabel.clip.height-52 &&
                        gLabels[i].position.y<hitLabel.clip.y+hitLabel.clip.height)
                    {
                        toast=true;
                        break;
                    }
                }
                if(toast)
                {
                    return;
                }
            }
            if(y!=gLastClickY)
            {
                gLastClickY=y;
                gStableFrames=0;
            }
            gStableFrames++;
            if(gStableFrames<3)
            {
                return;
            }
            sendInput(MousePosition, x, y);
            sendInput(MouseDown);
        }
    }
    if(step.action!=GuiAction::Type)
    {
        std::cout<<"GUI "<<step.text<<std::endl;
    }
    gSteps.eraseAt(0);
    gRelease=true;
    gAttempts=0;
    gStableFrames=0;
}

extern "C" void SetTestWindowFlags(unsigned int flags)
{
    SetConfigFlags(flags | FLAG_WINDOW_HIDDEN | FLAG_WINDOW_ALWAYS_RUN);
}

extern "C" void BeginTestClip(int x, int y, int width, int height)
{
    gClip.x=static_cast<float>(x);
    gClip.y=static_cast<float>(y);
    gClip.width=static_cast<float>(width);
    gClip.height=static_cast<float>(height);
    BeginScissorMode(x, y, width, height);
}

extern "C" void EndTestClip()
{
    EndScissorMode();
    gClip=Rectangle{};
}

extern "C" void CaptureTestText(Font f, const char* text, Vector2 p, float size, float spacing, Color tint)
{
    GuiLabel lbl;
    lbl.text=text;
    lbl.position=p;
    lbl.clip=gClip;
    gLabels.push_back(lbl);
    DrawTextEx(f, text, p, size, spacing, tint);
}

extern "C" int NextTestCharacter()
{
    if(gCharacters.empty())
    {
        return 0;
    }
    int ch=gCharacters[0];
    gCharacters.eraseAt(0);
    return ch;
}

extern "C" bool NextTestFrame()
{
    if(gSteps.empty())
    {
        return true;
    }
    advance();
    gLabels.clear();
    return false;
}

int main(int argc, char** argv)
{
    if(argc!=2)
    {
        return 2;
    }
    std::string tempBase=".";
#ifdef _WIN32
    char tempBuf[MAX_PATH]={};
    DWORD tlen=GetTempPathA(MAX_PATH, tempBuf);
    if(tlen>0 && tlen<MAX_PATH)
    {
        tempBase=std::string(tempBuf, tlen);
    }
#endif
    std::string data=joinPath(tempBase, "fastagram-gui-"+std::to_string(static_cast<long long>(std::time(nullptr))));
    try
    {
#ifdef _WIN32
        if(!CreateDirectoryA(data.c_str(), nullptr))
        {
            throw AppError("Test directory exists");
        }
#endif
        gDataPath=joinPath(data, "workspace");
        gExternalImage=joinPath(data, "outside.png");
        OwnedImage original(GenImageColor(100, 60, RED));
        ImageDrawRectangle(&original.get(), 70, 0, 30, 60, BLUE);
        if(!ExportImage(original.get(), gExternalImage.c_str()))
        {
            throw AppError("Could not create test photo");
        }
        gOriginalBytes=readBytes(gExternalImage);
        workflows();
        {
            Application app(gDataPath, argv[1], true);
            app.run(false, false, false);
        }
        Workspace reopened(gDataPath);
        reopened.load(false);
        if(!reopened.warnings().empty() || reopened.users.named("screen.test")!=nullptr ||
            reopened.users.named("prof.sara")==nullptr)
        {
            throw AppError("GUI account deletion failed after restart");
        }
        removeTree(data);
        std::cout<<"GUI workflows passed"<<std::endl;
        return 0;
    }
    catch(const AppError& e)
    {
        std::cerr<<e.what()<<std::endl<<"Fixture retained at "<<data<<std::endl;
        return 1;
    }
}
