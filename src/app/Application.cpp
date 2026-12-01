#include "Application.h"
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
#include <algorithm>
#include <iostream>
#include <memory>
#include <stdexcept>

namespace ftg {
Application::Application(std::filesystem::path data, std::filesystem::path resources, bool demo)
    : lock_(data), data_(std::move(data)), ui_(data_, std::move(resources)) {
    data_.load(demo);
    if (const auto* demoAccount = data_.users.named("ayesha")) ui_.demoAvailable = demoAccount->authenticates("campus26");
    if (data_.seededDemo()) seedImages();
    Theme::current().setDark(data_.settings.dark);
    screens_.setEntry(std::make_unique<LoginScreen>(ui_));
    registerTabs();
}
void Application::seedImages() {
    const auto root = ui_.resources / "images";
    const auto addPhoto = [this, &root](const char* username, const char* file, const char* caption) {
        const auto path = root / "art" / file;
        if (!std::filesystem::is_regular_file(path)) { std::cerr << "Demo image missing: " << path << '\n'; return; }
        const auto& owner = *data_.users.named(username);
        const auto original = ImageStore::load(path);
        PostDraft draft;
        draft.type = PostType::POST_PHOTO;
        draft.caption = caption;
        draft.images.push_back(ui_.images.save(ImageFolder::Posts, ImageStore::square(original, .5f, .5f, 1, 1080)));
        data_.posts.create(owner.id(), draft);
    };
    addPhoto("ayesha", "Library at golden hour.png", "The library looked especially good after class today. #campus");
    addPhoto("robotics", "Robotics lab workbench.png", "Getting the workshop kits ready in the lab. #robotics");
    for (const auto& item : {std::pair{"ayesha", "ayesha.png"}, std::pair{"hamza.k", "hamza.png"}, std::pair{"robotics", "robotics.png"}}) {
        const auto path = root / "avatars" / item.second;
        if (!std::filesystem::is_regular_file(path)) continue;
        const auto& user = *data_.users.named(item.first);
        const auto picture = ui_.images.save(ImageFolder::Avatars, ImageStore::load(path));
        data_.users.edit(user.id(), user.display(), user.bio(), picture, user.isPrivate());
    }
    data_.save();
}
void Application::registerTabs() {
    screens_.setTab(Tab::Home, std::make_unique<HomeScreen>(ui_));
    screens_.setTab(Tab::Create, std::make_unique<NewPostScreen>(ui_));
    screens_.setTab(Tab::Explore, std::make_unique<ExploreScreen>(ui_));
    screens_.setTab(Tab::Notifications, std::make_unique<NotificationsScreen>(ui_));
    const auto* active = data_.users.get(ui_.me());
    if (active && active->type() == AccountType::Society)
        screens_.setTab(Tab::Profile, std::make_unique<SocietyScreen>(ui_, active->id()));
    else screens_.setTab(Tab::Profile, std::make_unique<ProfileScreen>(ui_));
}
void Application::frame() {
    ui_.tooltip.clear();
    ui_.keys.clear();
    for (int key = GetKeyPressed(); key; key = GetKeyPressed()) ui_.keys.push_back(key);
    ui_.perform([this] { if (data_.tick(GetTime())) data_.save(); }, {}, false);
    ui_.dropped.clear();
    if (IsFileDropped()) {
        const auto incoming = LoadDroppedFiles();
        for (unsigned i = 0; i < incoming.count; ++i) ui_.dropped.push_back(std::filesystem::u8path(incoming.paths[i]));
        UnloadDroppedFiles(incoming);
    }
    const bool modal = ui_.modal.visible();
    const bool escape = ui_.pressed(KEY_ESCAPE);
    ui_.blockInput = modal;
    if (escape) {
        if (modal) ui_.modal.close();
        else screens_.back();
    }
    if (!modal && ui_.pressed(KEY_F11)) ToggleFullscreen();
    if (!modal && ui_.pressed(KEY_F1)) ui_.showLayout = !ui_.showLayout;
    const bool control = IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL) ||
        ui_.pressed(KEY_LEFT_CONTROL) || ui_.pressed(KEY_RIGHT_CONTROL);
    if (!modal && screens_.active() && screens_.hasTab(Tab::Create) && ui_.pressed(KEY_N) && control)
        screens_.select(Tab::Create);
    screens_.apply();
    if (revision_ != screens_.revision()) {
        revision_ = screens_.revision();
        ui_.focus = nullptr;
        ui_.selection = nullptr;
        ui_.fields.clear();
    }
    if (previousAccount_ != ui_.me()) {
        previousAccount_ = ui_.me();
        registerTabs();
    }
    if (!modal && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        ui_.focus = nullptr;
        ui_.selection = nullptr;
    }
    if (!modal && ui_.pressed(KEY_TAB) && !ui_.fields.empty()) {
        const auto item = std::find(ui_.fields.begin(), ui_.fields.end(), ui_.focus);
        const auto index = item == ui_.fields.end() ? 0 : static_cast<std::size_t>(item - ui_.fields.begin() + 1);
        ui_.focus = ui_.fields[index % ui_.fields.size()];
        ui_.selection = nullptr;
    }
    ui_.fields.clear();
    const auto width = static_cast<float>(std::min(GetScreenWidth(), 480));
    const auto height = static_cast<float>(GetScreenHeight());
    const float left = (static_cast<float>(GetScreenWidth()) - width) / 2.f;
    const auto& p = Theme::current().palette();
    const bool tabs = screens_.active();
    const float top = screens_.hasDetail() || tabs ? 64.f : 14.f;
    const float bottom = tabs ? 66.f : 0.f;
    SetMouseCursor(MOUSE_CURSOR_DEFAULT);
    BeginDrawing();
    ClearBackground(paint(p.backdrop));
    DrawRectangleRec({left, 0, width, height}, paint(p.background));
    if (top > 14.f) {
        DrawRectangleRec({left, 0, width, top}, paint(p.surface));
        DrawLine(static_cast<int>(left), 63, static_cast<int>(left + width), 63, paint(p.border));
        if (screens_.hasDetail()) {
            Button back({left + 14, 12, 66, 40}, "Back");
            back.allowInput(!modal);
            back.draw();
            if (back.clicked()) screens_.back();
        }
        const float titleX = screens_.hasDetail() ? 94.f : 18.f;
        label(screens_.hasDetail() ? screens_.current().title() : "FASTagram",
              {left + titleX, 19, width - titleX - (tabs && !screens_.hasDetail() ? 118.f : 18.f), 32}, 25, p.text);
        if (tabs && !screens_.hasDetail()) {
            const auto topLink = [&](Icon icon, float x, const char* hint) {
                const Rectangle box{x, 13, 40, 38};
                const bool hovered = !modal && CheckCollisionPointRec(GetMousePosition(), box);
                if (hovered) {
                    SetMouseCursor(MOUSE_CURSOR_POINTING_HAND);
                    ui_.tooltip = hint;
                }
                card(box, hovered ? p.hover : p.input, p.border);
                drawIcon(icon, {x + 20, 32}, 22, paint(p.accent));
                return hovered && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
            };
            if (topLink(Icon::Pin, left + width - 104, "Campus board")) screens_.push(std::make_unique<CampusScreen>(ui_));
            if (topLink(Icon::Send, left + width - 55, "Messages")) screens_.push(std::make_unique<ChatsScreen>(ui_));
        }
    }
    screens_.current().draw({left, top, width, height - top - bottom}, screens_);
    if (tabs) {
        const Rectangle nav{left, height - bottom, width, bottom};
        DrawRectangleRec(nav, paint(p.surface));
        DrawLine(static_cast<int>(left), static_cast<int>(nav.y), static_cast<int>(left + width), static_cast<int>(nav.y), paint(p.border));
        constexpr const char* names[]{"Home", "Explore", "New post", "Activity", "Profile"};
        constexpr const char* hints[]{"Home feed", "Explore and search", "New post (Ctrl+N)", "Notifications", "Your profile"};
        constexpr Icon icons[]{Icon::Home, Icon::Search, Icon::Plus, Icon::Bell, Icon::User};
        const float slot = (width - 16) / static_cast<float>(Tab::Count);
        for (unsigned i = 0; i < static_cast<unsigned>(Tab::Count); ++i) {
            const auto tab = static_cast<Tab>(i);
            const Rectangle box{left + 8 + slot * static_cast<float>(i), nav.y + 6, slot - 2, 54};
            const Vector2 center{box.x + box.width / 2, box.y + 17};
            const bool selected = tab == screens_.tab();
            const bool hovered = !modal && CheckCollisionPointRec(GetMousePosition(), box);
            if (selected || hovered) DrawRectangleRounded(box, .45f, 10, paint(selected ? p.input : p.hover));
            drawIcon(icons[i], center, 22, paint(selected ? p.accent : p.muted));
            const int labelWidth = textWidth(names[i], 13);
            label(names[i], {center.x - static_cast<float>(labelWidth) / 2, box.y + 34, box.width, 18},
                  13, selected ? p.accent : p.muted);
            if (hovered) {
                SetMouseCursor(MOUSE_CURSOR_POINTING_HAND);
                ui_.tooltip = hints[i];
                if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) screens_.select(tab);
            }
        }
    }
    ui_.toast.place({left + 16, height - bottom - 55, width - 32, 44});
    ui_.toast.draw();
    if (!modal) ui_.toast.update();
    if (ui_.showLayout) {
        const Rectangle area{left + 5, top, width - 10, height - top - bottom};
        DrawRectangleLinesEx(area, 1, paint(p.accent));
        label(std::to_string(GetScreenWidth()) + " x " + std::to_string(GetScreenHeight()) + " | F1 to hide",
              {left + 10, top + 4, width - 20, 16}, 13, p.accent);
    }
    if (lastTooltip_ != ui_.tooltip) { lastTooltip_ = ui_.tooltip; hoverAt_ = GetTime(); }
    if (!modal && !lastTooltip_.empty() && GetTime() - hoverAt_ >= .55) {
        const auto cursor = GetMousePosition();
        const auto w = std::min(width - 22, static_cast<float>(textWidth(lastTooltip_.c_str(), 14) + 20));
        const Rectangle box{std::clamp(cursor.x + 9, left + 9, left + width - w - 9),
            cursor.y < 53 ? cursor.y + 18 : cursor.y - 39, w, 29};
        card(box, p.surface, p.border);
        label(lastTooltip_, {box.x + 10, box.y + 7, w - 18, 18}, 14, p.text);
    }
    ui_.modal.place({0, 0, static_cast<float>(GetScreenWidth()), height});
    ui_.modal.draw();
    if (modal && !escape) ui_.modal.update();
    EndDrawing();
    screens_.apply();
}

int Application::run(bool smokeTest, bool demoView, bool capture) {
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_VSYNC_HINT);
    InitWindow(data_.settings.width, data_.settings.height, "FASTagram");
    if (!IsWindowReady()) throw std::runtime_error("raylib could not open the FASTagram window");
    SetWindowMinSize(360, 640);
    initializeDrawing(ui_.resources / "fonts");
    const auto appIcon = ui_.resources / "images" / "fastagram.png";
    if (std::filesystem::is_regular_file(appIcon)) {
        const auto pixels = ImageStore::load(appIcon);
        SetWindowIcon(pixels.get());
    }
    SetExitKey(KEY_NULL);
    SetTargetFPS(60);
    for (const auto& warning : data_.warnings()) std::cerr << warning << '\n';
    if (!data_.warnings().empty()) {
        ui_.modal.open("Data startup check", data_.warnings().front() +
            (data_.warnings().size() > 1 ? " More details are in the console." : ""));
    }
    if (demoView) {
        data_.session.open(data_.users.login("ayesha", "campus26"));
        screens_.setActive(true);
    }
    for (unsigned frameIndex = 0; !WindowShouldClose() && (!smokeTest || frameIndex < 4); ++frameIndex) {
        frame();
        if (!IsWindowFullscreen() && !IsWindowMinimized()) {
            data_.settings.width = GetScreenWidth();
            data_.settings.height = GetScreenHeight();
        }
    }
    if (capture) TakeScreenshot((data_.files.directory() / "smoke.png").u8string().c_str());
    screens_.clear();
    ui_.images.clear();
    releaseDrawing();
    const double end = GetTime();
    CloseWindow();
    data_.finish(end);
    return 0;
}
}
