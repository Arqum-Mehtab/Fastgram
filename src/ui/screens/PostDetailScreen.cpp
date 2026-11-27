#include "PostDetailScreen.h"
#include "ScreenManager.h"
#include "ui/Navigation.h"

namespace ftg {
PostDetailScreen::PostDetailScreen(UiContext& ui, Id post) : ScrollScreen(ui, "Post"), post_(post) {}
void PostDetailScreen::render(Page& page, ScreenManager& screens) {
    const auto* post = ui_.data.posts.get(post_);
    const auto me = ui_.me();
    if (!post || !ui_.data.posts.visible(me, *post)) { page.text("This post is unavailable."); return; }
    card_.draw(page, screens, *post, true);
    if (post->canClaim(me) && page.button("Mark claimed"))
        ui_.perform([&] { ui_.data.posts.claim(me, post_); }, "Item marked claimed.");
    if (post->author() == me) {
        if (!editing_ && page.button("Edit caption")) { caption_ = post->caption(); editing_ = true; }
        if (editing_) {
            page.field(caption_, "Caption", 200);
            const auto actions = page.row(36);
            if (page.button(Page::part(actions, 0, 2), "Cancel")) editing_ = false;
            if (page.button(Page::part(actions, 1, 2), "Save caption", true) &&
                ui_.perform([&] { ui_.data.posts.edit(me, post_, caption_); }, "Caption updated.")) editing_ = false;
        }
    }
    if (ui_.data.posts.mayDelete(me, *post) && page.button("Delete post")) {
        auto* context = &ui_;
        const auto id = post_;
        ui_.modal.open("Delete this post?", "You can restore it for five seconds after deletion.",
            [context, &screens, me, id] {
                if (!context->perform([=] { context->data.posts.erase(me, id, GetTime()); })) return;
                context->toast.show("Post deleted.", 5, [context, me, id] {
                    context->perform([=] { context->data.posts.undo(me, id, GetTime()); }, "Post restored.");
                });
                screens.back();
            });
    }
    page.heading("Comments", 23);
    if (replyingTo_) {
        const auto* reply = ui_.data.posts.comment(replyingTo_);
        if (!reply) replyingTo_ = 0;
        else {
            page.text("Replying to @" + ui_.data.users.require(reply->author()).username(), 14);
            if (page.button("Cancel reply")) replyingTo_ = 0;
        }
    }
    commentAt_ = page.region(0).y - page.viewport.y + scroll_.offset();
    const bool enter = page.field(comment_, replyingTo_ ? "Write a reply" : "Write a comment", 300);
    if ((page.button(replyingTo_ ? "Send reply" : "Add comment", true) || enter) &&
        ui_.perform([&] { ui_.data.posts.addComment(me, post_, replyingTo_, comment_); }, "Comment sent.")) {
        comment_.clear();
        collapsed_.erase(replyingTo_);
        replyingTo_ = 0;
    }
    thread(page, screens, 0, 0);
}
void PostDetailScreen::thread(Page& page, ScreenManager& screens, Id parent, unsigned depth) {
    for (const auto* item : ui_.data.posts.replies(ui_.me(), post_, parent)) {
        const auto id = item->id();
        const auto& person = ui_.data.users.require(item->author());
        auto header = page.row(29, 3);
        const float inset = static_cast<float>(std::min(depth, 6u)) * 10.f;
        header.x += inset; header.width -= inset;
        if (page.button(header, "@" + person.username() + "  /  " + item->time().label()))
            openProfile(ui_, screens, person.id());
        auto bounds = page.region(10000);
        bounds.x += inset; bounds.width -= inset;
        page.space(paragraph(item->text(), bounds, 16, page.palette.text) + 6);
        textLinks(page, screens, item->text());
        const auto bar = page.row(31, 5);
        const bool liked = item->liked(ui_.me());
        if (page.button(Page::part(bar, 0, 3), (liked ? "Liked " : "Like ") + std::to_string(item->likeCount()), liked))
            ui_.perform([&] { ui_.data.posts.likeComment(ui_.me(), id, !liked); });
        if (page.button(Page::part(bar, 1, 3), "Reply")) {
            replyingTo_ = id;
            scroll_.jump(commentAt_ - 45);
            ui_.focus = &comment_;
        }
        if (item->author() == ui_.me() && page.button(Page::part(bar, 2, 3), "Delete")) {
            auto* context = &ui_;
            ui_.modal.open("Delete comment?", "Replies stay in the discussion.", [context, id] {
                context->perform([=] { context->data.posts.deleteComment(context->me(), id); }, "Comment deleted.");
            });
        }
        if (!ui_.data.posts.replies(ui_.me(), post_, id).empty()) {
            if (page.button(collapsed_.count(id) ? "Show replies" : "Collapse replies")) {
                if (!collapsed_.erase(id)) collapsed_.insert(id);
            }
            if (!collapsed_.count(id)) thread(page, screens, id, depth + 1);
        }
        page.space(8);
    }
}
}
