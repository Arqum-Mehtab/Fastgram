#include "Navigation.h"
#include "core/TextParser.h"
#include "ui/screens/ProfileScreen.h"
#include "ui/screens/SocietyScreen.h"
#include "ui/screens/TagScreen.h"
#include "ui/widgets/Avatar.h"
#include <set>

namespace ftg {
void openProfile(UiContext& ui, ScreenManager& screens, Id id) {
    if (!ui.data.users.visible(ui.me(), id, false)) { ui.toast.show("This profile is unavailable."); return; }
    if (ui.data.users.require(id).type() == AccountType::Society) screens.push(std::make_unique<SocietyScreen>(ui, id));
    else screens.push(std::make_unique<ProfileScreen>(ui, id));
}
void textLinks(Page& page, ScreenManager& screens, std::string_view value) {
    std::set<std::string> shown;
    std::vector<Link> links;
    for (const auto& link : TextParser::links(value)) {
        if (shown.insert(link.prefix + link.token).second) links.push_back(link);
    }
    for (std::size_t i = 0; i < links.size(); i += 3) {
        const auto line = page.row(31, 7);
        const auto count = std::min<std::size_t>(3, links.size() - i);
        for (std::size_t j = 0; j < count; ++j) {
            const auto& link = links[i + j];
            if (!page.button(Page::part(line, static_cast<int>(j), 3), link.prefix + link.token)) continue;
            if (link.prefix == '#') screens.push(std::make_unique<TagScreen>(page.ui, link.token));
            else if (const auto* person = page.ui.data.users.named(link.token)) openProfile(page.ui, screens, person->id());
            else page.ui.toast.show("No account matches @" + link.token);
        }
    }
}
bool accountRow(Page& page, const Account& account, bool role) {
    const auto row = page.row(57);
    const bool over = page.interactive(row);
    card(row, over ? page.palette.hover : page.palette.surface, page.palette.border);
    Avatar({row.x + 9, row.y + 8, 40, 40}, account.display()).draw();
    if (!account.avatar().empty())
        page.ui.images.draw(ImageFolder::Avatars, account.avatar(), {row.x + 9, row.y + 8, 40, 40});
    label(account.display(), {row.x + 60, row.y + 8, row.width - 82, 20}, 18, page.palette.text);
    label("@" + account.username() + (role ? "  /  " + std::string(account.role()) : ""),
          {row.x + 60, row.y + 31, row.width - 82, 18}, 14, page.palette.muted);
    if (over) SetMouseCursor(MOUSE_CURSOR_POINTING_HAND);
    return over && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}
}
