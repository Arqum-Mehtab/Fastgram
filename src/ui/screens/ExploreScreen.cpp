#include "ExploreScreen.h"
#include "TagScreen.h"
#include "services/SearchEngine.h"
#include "ui/Navigation.h"
#include <algorithm>

namespace ftg {
ExploreScreen::ExploreScreen(UiContext& ui) : ScrollScreen(ui, "Explore") {}
void ExploreScreen::render(Page& page, ScreenManager& screens) {
    page.heading("Explore");
    page.field(query_, "Find people, captions or #tags", 100);
    const auto modes = page.row(36, 16);
    const char* names[]{"Posts", "People", "Tags"};
    for (int i = 0; i < 3; ++i)
        if (page.button(Page::part(modes, i, 3), names[i], i == mode_)) mode_ = i;
    const SearchEngine search(ui_.data.users, ui_.data.posts);
    if (mode_ == 1) {
        const auto matches = search.people(ui_.me(), query_);
        if (matches.empty()) page.text("No people match this search.");
        for (const auto* user : matches) if (accountRow(page, *user, true)) openProfile(ui_, screens, user->id());
        return;
    }
    if (mode_ == 2) {
        const auto tags = search.tags(ui_.me(), query_);
        if (tags.empty()) page.text("No tags match this search.");
        for (const auto& tag : tags) if (page.button("#" + tag)) screens.push(std::make_unique<TagScreen>(ui_, tag));
        return;
    }
    const auto results = query_.empty() ? ui_.data.posts.explore(ui_.me()) : search.captions(ui_.me(), query_);
    if (results.empty()) page.text("No posts match this search.");
    const auto width = Page::part(page.region(0), 0, 3).width;
    for (std::size_t i = 0; i < results.size(); i += 3) {
        const auto row = page.row(width, 6);
        for (std::size_t j = 0; j < std::min<std::size_t>(3, results.size() - i); ++j)
            grid_.tile(page, screens, Page::part(row, static_cast<int>(j), 3), *results[i + j]);
    }
}
}
