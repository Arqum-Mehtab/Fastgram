#include "ChatScreen.h"
#include "ImagePickerScreen.h"
#include "ui/Navigation.h"
#include <algorithm>

namespace ftg {
ChatScreen::ChatScreen(UiContext& ui, Id peer)
    : Screen(ui.data.users.require(peer).display()), ui_(ui), peer_(peer) {}
bool ChatScreen::image(const std::filesystem::path& path) {
    return ui_.perform([&] {
        const auto original = ImageStore::load(path);
        const auto crop = ImageStore::square(original, .5f, .5f, 1, 1080);
        const auto key = ui_.images.save(ImageFolder::Messages, crop);
        ui_.data.chats.send(ui_.me(), peer_, MessageKind::Image, key, GetTime());
    }, "Photo sent.");
}
void ChatScreen::send() {
    if (ui_.perform([this] { ui_.data.chats.send(ui_.me(), peer_, MessageKind::Text, message_, GetTime()); }))
        message_.clear();
}
void ChatScreen::draw(Rectangle content, ScreenManager& screens) {
    if (!ui_.data.users.visible(ui_.me(), peer_, false)) {
        Page page(ui_, content, messages_);
        page.text("This conversation is unavailable.");
        return;
    }
    if (!ui_.blockInput) for (const auto& dropped : ui_.dropped) image(dropped);
    const auto* chat = ui_.data.chats.conversation(ui_.me(), peer_);
    if (chat && chat->unread(ui_.me())) ui_.perform([this] { ui_.data.chats.seen(ui_.me(), peer_); });
    const auto& peer = ui_.data.users.require(peer_);
    constexpr float composer = 137;
    {
        Page page(ui_, {content.x, content.y, content.width, content.height - composer}, messages_);
        if (accountRow(page, peer, true)) openProfile(ui_, screens, peer_);
        if (!chat) page.text("Start the conversation with a message below.");
        if (chat) {
            for (const auto& item : chat->messages()) {
                const auto& message = *item;
                const bool mine = message.sender() == ui_.me();
                const auto row = page.region(0);
                const float width = std::min(row.width - 26, 300.f);
                const float x = mine ? row.x + row.width - width : row.x;
                const std::string_view text = message.text();
                const float height = message.image().empty() ?
                    paragraph(text, {x + 12, 0, width - 24, 10000}, 16, page.palette.text, false) + 21 :
                    std::min(width, 208.f) + 20;
                const auto line = page.row(height, 17);
                const Rectangle bubble{x, line.y, width, line.height};
                card(bubble, mine ? page.palette.hover : page.palette.surface, page.palette.border);
                if (message.image().empty()) {
                    paragraph(text, {bubble.x + 12, bubble.y + 10, bubble.width - 24, bubble.height}, 16, page.palette.text);
                } else if (CheckCollisionRecs(bubble, page.viewport)) {
                    const float side = bubble.height - 20;
                    if (!ui_.images.draw(ImageFolder::Messages, message.image(), {x + 10, bubble.y + 10, side, side}))
                        label("Photo unavailable", {x + 12, bubble.y + 12, width - 24, 22}, 15, page.palette.muted);
                }
                const auto info = message.time().label() + (mine ? "  /  " + std::string(message.deliveryLabel()) : "");
                label(info, {x + 6, bubble.y + bubble.height + 3, width - 12, 15}, 12, page.palette.muted);
                if (!text.empty()) textLinks(page, screens, text);
            }
        }
    }
    if (chat && chat->latest().id() != latest_) { latest_ = chat->latest().id(); messages_.toEnd(); }
    {
        const auto y = content.y + content.height - composer;
        const auto& p = Theme::current().palette();
        DrawLine(static_cast<int>(content.x), static_cast<int>(y), static_cast<int>(content.x + content.width),
                 static_cast<int>(y), paint(p.border));
        Page page(ui_, {content.x, y, content.width, composer}, compose_, 9);
        const bool submit = page.field(message_, "Message @" + peer.username(), 600);
        const auto line = page.row(36);
        if (page.button(Page::part(line, 0, 2), "Attach photo"))
            screens.push(std::make_unique<ImagePickerScreen>(ui_, [this](const auto& path) { return image(path); }));
        if (page.button(Page::part(line, 1, 2), "Send", true) || submit) send();
    }
}
}
