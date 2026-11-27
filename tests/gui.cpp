#include "app/Application.h"
#include <algorithm>
#include <chrono>
#include <deque>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>

void dropTestImage(void* window, const std::filesystem::path& path);
namespace {
using namespace ftg;
struct Label { std::string text; Vector2 position; Rectangle clip; };
enum class Action { Click, Expect, Type, Key, Drop, VerifyPhoto, SelectDot, VerifyDot };
struct Step { Action action; std::string text; int dx = 0, dy = 0; };
std::vector<Label> labels;
std::deque<Step> steps;
std::deque<int> characters;
Rectangle clip{};
bool release = true;
int heldKey = 0, attempts = 0;
int lastClickY = -10000, stableFrames = 0;
std::filesystem::path dataPath, externalImage;
std::vector<char> originalBytes;
std::vector<char> readBytes(const std::filesystem::path& path) {
    std::ifstream file(path,std::ios::binary);
    if (!file) throw std::runtime_error("Missing test image");
    return {std::istreambuf_iterator<char>(file),std::istreambuf_iterator<char>()};
}

void verifyEditedPhoto() {
    Workspace saved(dataPath);
    saved.load(false);
    const auto* author=saved.users.named("screen.test");
    if (!author || readBytes(externalImage)!=originalBytes) throw std::runtime_error("Source image changed");
    for (const auto* p:saved.posts.profile(author->id(),author->id())) {
        if (p->caption()!="Square picture" || p->images().size()!=1) continue;
        const auto image=ImageStore::load(dataPath/"images"/"posts"/p->images().front());
        const auto center=GetImageColor(image.get(),image.get().width/2,image.get().height/2);
        if (image.get().width!=image.get().height || center.b<=center.r)
            throw std::runtime_error("Crop did not select the blue edge of the image");
        return;
    }
    throw std::runtime_error("Published test photo is missing");
}

void button(std::string text, int dx = 2, int dy = 6) { steps.push_back({Action::Click, std::move(text), dx, dy}); }
void expect(std::string text) { steps.push_back({Action::Expect, std::move(text)}); }
void type(std::string text) { steps.push_back({Action::Type, std::move(text)}); }
void field(std::string label, std::string value) { button(std::move(label), 20, 40); type(std::move(value)); }
void key(int code) { steps.push_back({Action::Key, {}, code}); }
void login(const std::string& username, const std::string& password) {
    field("Username", username); field("Password", password); button("Sign in"); expect("Newest");
}
void settings() { button("Profile"); button("Settings"); expect("Appearance"); }

void workflows() {
    button("Sign in"); expect("Username");
    button("Create a student account");
    field("Username", "screen.test"); field("Display name", "Screen Tester");
    field("Roll number (i26-1234)", "i26-9666"); field("Password (8+ characters)", "testpass1");
    button("Create account"); expect("Sign in"); login("screen.test", "testpass1");
    settings(); button("Sign in to another account"); login("ayesha", "campus26");
    settings(); button("Switch to @screen.test"); button("Profile"); expect("Screen Tester");
    button("Edit profile"); field("Bio", "Testing the profile editor");
    button("Choose photo"); button("Study notes and coffee"); button("Save profile");
    expect("Testing the profile editor");
    button("New post"); field("Caption", "Meeting @ayesha #screen"); button("Publish");
    expect("Meeting @ayesha #screen"); button("@ayesha"); expect("Ayesha Rehman");
    button("Follow"); expect("1 followers"); button("1 followers"); field("Search people","tester");
    button("Screen Tester"); button("1 following"); field("Search people","ayesha");
    button("Ayesha Rehman"); button("Unfollow"); expect("0 followers");
    button("Home"); button("Comments 0"); field("Write a comment","Root test comment");
    button("Add comment"); expect("Root test comment"); button("Reply");
    field("Write a reply","Nested test reply"); button("Send reply"); expect("Nested test reply");
    button("Collapse replies"); expect("Show replies"); button("Show replies"); expect("Nested test reply");
    button("Back"); button("New post"); button("Photo"); field("Caption","Square picture");
    steps.push_back({Action::Drop,{}}); expect("outside.png"); button("Crop scale",175);
    button("Crop horizontal",431); button("Remove selected image");
    steps.push_back({Action::Drop,{}}); expect("outside.png"); button("Crop scale",175); button("Crop horizontal",431);
    button("Publish"); expect("Newest"); expect("Square picture"); steps.push_back({Action::VerifyPhoto,{}});
    button("Square picture"); expect("0 comments"); button("Like  0"); expect("Liked  1");
    button("Back"); button("New post"); button("Carousel"); field("Caption","Five campus pictures");
    const char* images[]{"Library at golden hour","Robotics lab workbench","Study notes and coffee"};
    for (int i=0; i<5; ++i) { button("Browse images"); button(images[i%3]); }
    button("Browse images"); button(images[0]); expect("Remove an image before adding another.");
    button("Back"); button("Publish"); expect("Five campus pictures"); button(">"); steps.push_back({Action::VerifyDot,">",1});
    button("<"); steps.push_back({Action::VerifyDot,">",0}); steps.push_back({Action::SelectDot,">",4});
    steps.push_back({Action::VerifyDot,">",4});
    button("New post"); button("Poll"); field("Question","Pick a room"); field("Option 1","Lab A");
    field("Option 2","Lab B"); button("Publish"); expect("Pick a room");
    button("New post"); button("Lost / found"); field("Item","Test notebook"); field("Place","Room 6");
    button("Publish"); expect("Test notebook");
    settings(); button("Sign in to another account"); login("prof.sara","campus26");
    button("New post"); button("Notice"); field("Caption","Faculty test notice"); button("Publish");
    expect("Faculty test notice"); settings(); button("Switch to @screen.test");
    settings(); button("Delete account"); expect("Delete account?"); button("Cancel"); expect("Appearance");
    button("Log out"); expect("Sign in"); login("screen.test","testpass1");
    settings(); button("Delete account"); button("Confirm"); expect("Sign in");
}

// The numeric event types are defined in the bundled raylib rcore.c.
enum RayInput { KeyUp=1, KeyDown=2, MouseUp=5, MouseDown=6, MousePosition=7, MouseWheel=8 };
void input(RayInput event, int a=0, int b=0) {
    PlayAutomationEvent({0, static_cast<unsigned>(event), {a,b,0,0}});
}
void advance() {
    if (release) {
        input(MouseUp);
        if (heldKey) input(KeyUp,heldKey);
        heldKey=0; release=false; return;
    }
    const auto& step=steps.front();
    if (++attempts>600) {
        std::string diagnostic;
        for (const auto& item : labels) diagnostic += " [" + item.text + "]";
        throw std::runtime_error("GUI did not reach '" + step.text + "'. Screen:" + diagnostic);
    }
    if (step.action==Action::Drop) dropTestImage(GetWindowHandle(),externalImage);
    else if (step.action==Action::VerifyPhoto) verifyEditedPhoto();
    else if (step.action==Action::Type) characters.assign(step.text.begin(),step.text.end());
    else if (step.action==Action::Key) { heldKey=step.dx; input(KeyDown,heldKey); }
    else {
        // Later labels belong to foreground dialogs and controls beneath page headings.
        const auto it=std::find_if(labels.rbegin(),labels.rend(),[&](const Label& l){return l.text==step.text;});
        if (it==labels.rend()) return;
        if (step.action==Action::VerifyDot || step.action==Action::SelectDot) {
            const int x=GetScreenWidth()/2+(step.dx-2)*12;
            const int y=static_cast<int>(it->position.y)+8;
            if (step.action==Action::SelectDot) { input(MousePosition,x,y); input(MouseDown); }
            else {
                OwnedImage frame(LoadImageFromScreen());
                if (ColorToInt(GetImageColor(frame.get(),x,y))!=ColorToInt(paint(Theme::current().palette().accent)))
                    throw std::runtime_error("Carousel selection marker did not follow the arrow or dot");
            }
        } else if (step.action==Action::Click) {
            const int x=static_cast<int>(it->position.x)+step.dx;
            const int y=static_cast<int>(it->position.y)+step.dy;
            if (it->clip.height>0 && (y<it->clip.y+3 || y>it->clip.y+it->clip.height-5)) {
                if (attempts%8==1) {
                    input(MousePosition,static_cast<int>(it->clip.x+it->clip.width/2),static_cast<int>(it->clip.y+it->clip.height/2));
                    input(MouseWheel,0,y<it->clip.y+3 ? 2 : -2);
                }
                return;
            }
            if (it->clip.height>0 && y>it->clip.y+it->clip.height-57) {
                const bool toast=std::any_of(labels.begin(),labels.end(),[&](const Label& l) {
                    return l.clip.height==0 && l.position.y>=it->clip.y+it->clip.height-52 &&
                           l.position.y<it->clip.y+it->clip.height;
                });
                if (toast) return;
            }
            if (y!=lastClickY) { lastClickY=y; stableFrames=0; }
            if (++stableFrames<3) return;
            input(MousePosition,x,y); input(MouseDown);
        }
    }
    if (step.action!=Action::Type) std::cout << "GUI " << step.text << '\n';
    steps.pop_front(); release=true; attempts=0; stableFrames=0;
}
}

// The test target redirects these calls in its own copy of the application.
// Drawing still goes through raylib. Mouse events enter raylib's private queue.
extern "C" void SetTestWindowFlags(unsigned flags) { SetConfigFlags(flags | FLAG_WINDOW_HIDDEN | FLAG_WINDOW_ALWAYS_RUN); }
extern "C" void BeginTestClip(int x,int y,int width,int height) {
    clip={static_cast<float>(x),static_cast<float>(y),static_cast<float>(width),static_cast<float>(height)};
    BeginScissorMode(x,y,width,height);
}
extern "C" void EndTestClip() { EndScissorMode(); clip={}; }
extern "C" void CaptureTestText(Font f,const char* text,Vector2 p,float size,float spacing,Color tint) {
    labels.push_back({text,p,clip}); DrawTextEx(f,text,p,size,spacing,tint);
}
extern "C" int NextTestCharacter() {
    if (characters.empty()) return 0;
    const int ch=characters.front(); characters.pop_front(); return ch;
}
extern "C" bool NextTestFrame() {
    if (steps.empty()) return true;
    advance(); labels.clear(); return false;
}

int main(int argc,char** argv) {
    if (argc!=2) return 2;
    const auto data=std::filesystem::temp_directory_path()/("fastagram-gui-"+
        std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    try {
        if (!std::filesystem::create_directory(data)) throw std::runtime_error("Test directory exists");
        dataPath=data/"workspace"; externalImage=data/"outside.png";
        OwnedImage original(GenImageColor(100,60,RED));
        ImageDrawRectangle(&original.get(),70,0,30,60,BLUE);
        if (!ExportImage(original.get(),externalImage.string().c_str())) throw std::runtime_error("Could not create test photo");
        originalBytes=readBytes(externalImage);
        workflows();
        { ftg::Application app(dataPath,argv[1],true); app.run(false,false,false); }
        ftg::Workspace reopened(dataPath); reopened.load(false);
        if (!reopened.warnings().empty() || reopened.users.named("screen.test") ||
            !reopened.users.named("prof.sara")) throw std::runtime_error("GUI account deletion failed after restart");
        std::filesystem::remove_all(data);
        std::cout << "GUI workflows passed\n"; return 0;
    } catch(const std::exception& e) {
        std::cerr << e.what() << "\nFixture retained at " << data << '\n'; return 1;
    }
}
