#include "PostCard.h"
#include "Navigation.h"
#include "ui/screens/PostDetailScreen.h"
#include "ui/widgets/Avatar.h"
#include <algorithm>

namespace ftg {
void PostCard::thumbnail(Page& page, Rectangle area, const Post& post, std::size_t selected) {
    if (!post.images().empty() && page.ui.images.draw(ImageFolder::Posts, post.images()[selected], area)) return;
    card(area, page.palette.input, page.palette.border);
    const float padding = std::min(13.f, area.width / 8);
    label(post.kind(), {area.x + padding, area.y + padding, area.width - 2 * padding, 18}, 13, page.palette.accent);
    paragraph(post.images().empty() ? (post.title().empty() ? post.caption() : post.title()) : "Image unavailable",
              {area.x + padding, area.y + padding + 23, area.width - 2 * padding, area.height - padding - 28},
              area.width > 180 ? 20 : 14, page.palette.text);
}
void PostCard::tile(Page& page, ScreenManager& screens, Rectangle area, const Post& post) {
    if (!CheckCollisionRecs(page.viewport, area)) return;
    thumbnail(page, area, post, 0);
    if (page.interactive(area)) {
        SetMouseCursor(MOUSE_CURSOR_POINTING_HAND);
        DrawRectangleLinesEx(area, 2, paint(page.palette.accent));
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) screens.push(std::make_unique<PostDetailScreen>(page.ui, post.id()));
    }
}
void PostCard::draw(Page& page, ScreenManager& screens, const Post& post, bool detail) {
    const auto& user = page.ui.data.users.require(post.author());
    const auto header = page.row(55, 9);
    card(header, page.palette.surface, page.palette.border);
    Avatar({header.x + 8, header.y + 7, 41, 41}, user.display()).draw();
    if (!user.avatar().empty()) page.ui.images.draw(ImageFolder::Avatars, user.avatar(), {header.x + 8, header.y + 7, 41, 41});
    const Rectangle author{header.x + 58, header.y + 7, header.width - 60, 25};
    label(user.display() + "  @" + user.username(), author, 17, page.palette.text);
    label(std::string(post.kind()) + "  /  " + post.time().label(),
          {author.x, header.y + 32, author.width, 15}, 13, page.palette.muted);
    if (page.interactive(header)) {
        SetMouseCursor(MOUSE_CURSOR_POINTING_HAND);
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) openProfile(page.ui, screens, user.id());
    }
    if (!post.title().empty()) page.heading(post.title(), 23);
    if (!post.state().empty()) page.text(post.state(), 15);
    if (!post.images().empty()) {
        const auto i = post.id();
        auto& shown = positions_[i];
        shown = std::min(shown, post.images().size() - 1);
        const auto area = page.row(header.width);
        if (CheckCollisionRecs(page.viewport, area)) thumbnail(page, area, post, shown);
        const auto now = GetTime();
        if (page.interactive(area)) {
            SetMouseCursor(MOUSE_CURSOR_POINTING_HAND);
            if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                if (lastClick_ == i && now - clickTime_ <= .32) {
                    page.ui.perform([&] { page.ui.data.posts.like(page.ui.me(), i, true); });
                    lastClick_ = 0;
                } else { lastClick_ = i; clickTime_ = now; }
            }
        }
        if (lastClick_ == i && now - clickTime_ > .32) {
            lastClick_ = 0;
            if (!detail && now - clickTime_ < .70) screens.push(std::make_unique<PostDetailScreen>(page.ui, i));
        }
        if (post.images().size() > 1) {
            const auto controls = page.row(33);
            if (page.button(Page::part(controls, 0, 3), "<")) shown = (shown + post.images().size() - 1) % post.images().size();
            const auto center = Page::part(controls, 1, 3);
            const auto start = center.x + center.width / 2 - 6.f * static_cast<float>(post.images().size() - 1);
            for (std::size_t index = 0; index < post.images().size(); ++index) {
                const float x = start + static_cast<float>(index) * 12.f;
                if (page.interactive({x - 6.f, center.y, 12.f, center.height})) {
                    SetMouseCursor(MOUSE_CURSOR_POINTING_HAND);
                    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) shown = index;
                }
                DrawCircleV({x, center.y + 16}, index == shown ? 4.f : 3.f,
                            paint(index == shown ? page.palette.accent : page.palette.border));
            }
            if (page.button(Page::part(controls, 2, 3), ">")) shown = (shown + 1) % post.images().size();
        }
    }
    if (!post.caption().empty()) {
        const auto start = page.region(0);
        page.text(post.caption(), 17, false);
        const auto end = page.region(0);
        if (!detail && page.interactive({start.x, start.y, start.width, end.y - start.y})) {
            SetMouseCursor(MOUSE_CURSOR_POINTING_HAND);
            if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) screens.push(std::make_unique<PostDetailScreen>(page.ui, post.id()));
        }
        textLinks(page, screens, post.caption());
    }
    const Id me = page.ui.me(), id = post.id();
    for (std::size_t i = 0; i < post.options().size(); ++i) {
        const auto option = post.options()[i] + "   " + std::to_string(post.votes(i));
        auto area = page.row(38);
        if (post.voted(me)) {
            card(area, page.palette.input, page.palette.border);
            label(option, {area.x + 10, area.y + 10, area.width - 20, area.height}, 16, page.palette.text);
        } else if (page.button(area, option)) page.ui.perform([&] { page.ui.data.posts.vote(me, id, i); }, "Vote recorded.");
    }
    const auto interactions = page.row(36, 20);
    const bool liked = post.liked(me);
    if (page.button(Page::part(interactions, 0, 2), (liked ? "Liked" : "Like") + std::string("  ") +
                    std::to_string(post.likeCount()), liked))
        page.ui.perform([&] { page.ui.data.posts.like(me, id, !liked); });
    const auto comments = page.ui.data.posts.commentCount(me, id);
    if (detail) {
        const auto box = Page::part(interactions, 1, 2);
        label(std::to_string(comments) + " comments", {box.x + 8, box.y + 10, box.width - 14, 20}, 15, page.palette.muted);
    } else if (page.button(Page::part(interactions, 1, 2), "Comments " + std::to_string(comments))) {
        screens.push(std::make_unique<PostDetailScreen>(page.ui, id));
    }
}
}
