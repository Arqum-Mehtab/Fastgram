#include "Application.h"
#include "ui/screens/StartupScreen.h"
#include "ui/widgets/Button.h"
#include <algorithm>
#include <memory>
#include <stdexcept>

namespace ftg {
Application::Application() {
    screens_.setEntry(std::make_unique<StartupScreen>());
}

void Application::frame() {
    if (IsKeyPressed(KEY_ESCAPE)) screens_.back();
    if (IsKeyPressed(KEY_F11)) ToggleFullscreen();
    screens_.apply();
    const auto width = static_cast<float>(std::min(GetScreenWidth(), 480));
    const auto height = static_cast<float>(GetScreenHeight());
    const float left = (static_cast<float>(GetScreenWidth()) - width) / 2.f;
    const auto& p = Theme::current().palette();
    SetMouseCursor(MOUSE_CURSOR_DEFAULT);
    BeginDrawing();
    ClearBackground(paint(p.backdrop));
    DrawRectangleRec({left, 0, width, height}, paint(p.background));
    DrawRectangleRec({left, 0, width, 58}, paint(p.surface));
    DrawLine(static_cast<int>(left), 57, static_cast<int>(left + width), 57, paint(p.border));
    if (screens_.hasDetail()) {
        Button back({left + 14, 10, 64, 38}, "Back");
        back.draw();
        if (back.clicked()) screens_.back();
    }
    DrawText("FASTagram", static_cast<int>(left + (screens_.hasDetail() ? 94.f : 20.f)), 17, 24, paint(p.text));
    screens_.current().draw({left, 58, width, height - 58}, screens_);
    EndDrawing();
    screens_.apply();
}

int Application::run(bool smokeTest) {
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_VSYNC_HINT);
    InitWindow(480, 820, "FASTagram");
    if (!IsWindowReady()) throw std::runtime_error("raylib could not open the FASTagram window");
    SetWindowMinSize(360, 640);
    SetExitKey(KEY_NULL);
    SetTargetFPS(60);
    if (smokeTest) {
        for (int i = 0; i < 4; ++i) frame();
    } else {
        while (!WindowShouldClose()) frame();
    }
    CloseWindow();
    return 0;
}
}
