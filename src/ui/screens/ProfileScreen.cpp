#include "ProfileScreen.h"
#include "ChatScreen.h"
#include "EditProfileScreen.h"
#include "PeopleScreen.h"
#include "ScreenManager.h"
#include "SettingsScreen.h"
#include "ui/Navigation.h"
#include "ui/widgets/Avatar.h"
#include <algorithm>

namespace ftg {
ProfileScreen::ProfileScreen(UiContext& context, Id profile, std::string title)
    : ScrollScreen(context, std::move(title)), profile_(profile) {}
void ProfileScreen::render(Page& page, ScreenManager& screens) {
    const auto me = ui_.me(), id = profile_ ? profile_ : me;
    auto& data = ui_.data;
    if (!data.users.visible(me, id, false)) { page.text("This profile is unavailable."); return; }
    const auto& user = data.users.require(id);
    const bool visible = data.users.visible(me, id, true);
    const auto header = page.row(76, 14);
    const Rectangle avatar{header.x, header.y, 68, 68};
    Avatar(avatar, user.display()).draw();
    if (!user.avatar().empty()) ui_.images.draw(ImageFolder::Avatars, user.avatar(), avatar);
    label(user.display(), {header.x + 82, header.y + 6, header.width - 82, 32}, 27, page.palette.text);
    label("@" + user.username() + "   /   " + user.role(), {header.x + 82, header.y + 41, header.width - 82, 22},
          15, page.palette.muted);
    const auto actions = page.row(41, 11);
    if (me == id) {
        if (page.button(Page::part(actions, 0, 2), "Edit profile", true)) screens.push(std::make_unique<EditProfileScreen>(ui_));
        if (page.button(Page::part(actions, 1, 2), "Settings")) screens.push(std::make_unique<SettingsScreen>(ui_));
    } else {
        const char* follow = data.users.has(me, id, Relation::Follow) ? "Unfollow" :
            data.users.has(me, id, Relation::Pending) ? "Cancel request" : user.isPrivate() ? "Request follow" : "Follow";
        if (page.button(Page::part(actions, 0, 2), follow, true)) ui_.perform([&] { data.users.follow(me, id); });
        if (page.button(Page::part(actions, 1, 2), "Message")) screens.push(std::make_unique<ChatScreen>(ui_, id));
        if (page.button(showOptions_ ? "Hide profile options" : "Profile options")) showOptions_ = !showOptions_;
        if (showOptions_) {
            const auto options = page.row(37);
            const bool mute = data.users.has(me, id, Relation::Mute);
            const bool restrict = data.users.has(me, id, Relation::Restrict);
            if (page.button(Page::part(options, 0, 3), mute ? "Unmute" : "Mute"))
                ui_.perform([&] { data.users.toggle(me, id, Relation::Mute); }, mute ? "Posts unmuted." : "Posts muted.");
            if (page.button(Page::part(options, 1, 3), restrict ? "Unrestrict" : "Restrict"))
                ui_.perform([&] { data.users.toggle(me, id, Relation::Restrict); }, restrict ? "Restriction removed." : "Account restricted.");
            if (page.button(Page::part(options, 2, 3), "Block")) {
                auto* context = &ui_;
                ui_.modal.open("Block this account?", "The follow relationship will end and this profile, its posts, messages "
                    "and notifications will be hidden for both accounts.", [context, &screens, me, id] {
                    if (context->perform([=] { context->data.users.toggle(me, id, Relation::Block); }, "Account blocked."))
                        screens.back();
                });
            }
        }
    }
    if (!visible) {
        page.space(10);
        page.heading("Private account", 21);
        page.text("Only approved followers can see this profile's posts.");
        return;
    }
    if (!user.bio().empty()) {
        page.text(user.bio(), 17, false);
        textLinks(page, screens, user.bio());
    }
    const auto posts = data.posts.profile(me, id);
    const auto people = [&](bool followers) {
        auto rows = data.users.connected(id, followers);
        rows.erase(std::remove_if(rows.begin(), rows.end(), [&](Id person) { return !data.users.visible(me, person, false); }), rows.end());
        return rows;
    };
    const auto followers = people(true), following = people(false);
    const auto count = page.row(35, 16);
    const auto postBox = Page::part(count, 0, 3);
    label(std::to_string(posts.size()) + " posts", {postBox.x + 5, postBox.y + 10, postBox.width - 5, 20}, 15, page.palette.text);
    if (page.button(Page::part(count, 1, 3), std::to_string(followers.size()) + " followers"))
        screens.push(std::make_unique<PeopleScreen>(ui_, "Followers", followers));
    if (page.button(Page::part(count, 2, 3), std::to_string(following.size()) + " following"))
        screens.push(std::make_unique<PeopleScreen>(ui_, "Following", following));
    const auto streak = data.groups.streak(id).current();
    if (streak > 0) page.text(std::to_string(streak) + "-day posting streak", 14);
    for (const auto& badge : data.groups.badges(id)) page.text("Badge  /  " + badge, 14);
    extras(page, screens, id);
    const auto tabs = page.row(36, 12);
    if (page.button(Page::part(tabs, 0, 2), "Posts", !photos_)) photos_ = false;
    if (page.button(Page::part(tabs, 1, 2), "Photo grid", photos_)) photos_ = true;
    if (!photos_) {
        if (posts.empty()) page.text("No posts yet.");
        for (const auto* post : posts) cards_.draw(page, screens, *post);
        return;
    }
    std::vector<const Post*> images;
    for (const auto* post : posts) if (!post->images().empty()) images.push_back(post);
    if (images.empty()) page.text("No photos yet.");
    const float width = Page::part(page.region(0), 0, 3).width;
    for (std::size_t i = 0; i < images.size(); i += 3) {
        const auto line = page.row(width, 6);
        for (std::size_t j = 0; j < std::min<std::size_t>(3, images.size() - i); ++j)
            cards_.tile(page, screens, Page::part(line, static_cast<int>(j), 3), *images[i + j]);
    }
}
}
