#include "StartupScreen.h"
#include "ScreenManager.h"
#include "ui/widgets/Button.h"
#include <memory>

namespace ftg {
StartupScreen::StartupScreen() : Screen("FASTagram") {}
void StartupScreen::draw(Rectangle content, ScreenManager& screens) {
    const auto& p = Theme::current().palette();
    const float x = content.x + 28, y = content.y + 96;
    DrawCircle(static_cast<int>(x + 27), static_cast<int>(y + 27), 27, paint(p.accent));
    DrawText("F", static_cast<int>(x + 19), static_cast<int>(y + 12), 31, paint(p.onAccent));
    DrawText("FASTagram", static_cast<int>(x), static_cast<int>(y + 76), 40, paint(p.text));
    DrawText("A desktop app for campus life", static_cast<int>(x), static_cast<int>(y + 129), 18, paint(p.muted));
    if (screens.hasDetail()) return;
    Button appearance({x, y + 188, content.width - 56, 46}, "Open appearance preview");
    appearance.draw();
    if (appearance.clicked()) screens.push(std::make_unique<StartupScreen>());
    Button theme({x, y + 246, content.width - 56, 46}, "Switch theme", true);
    theme.draw();
    if (theme.clicked()) Theme::current().setDark(!Theme::current().dark());
}
}
