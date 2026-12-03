#include "ChatScreen.h"
#include "ImagePickerScreen.h"
#include "ui/Navigation.h"

ChatScreen::ChatScreen(UiContext& ui, Id peer)
    : Screen(ui.data.users.require(peer).display()), ui_(ui), peer_(peer)
{
}

bool ChatScreen::onPickImage(const std::string& path, void* context)
{
    return static_cast<ChatScreen*>(context)->image(path);
}

bool ChatScreen::image(const std::string& path)
{
    return ui_.perform([&]() {
        OwnedImage original=ImageStore::load(path);
        OwnedImage crop=ImageStore::square(original, .5f, .5f, 1, 1080);
        std::string key=ui_.images.save(ImageFolder::Messages, crop);
        ui_.data.chats.send(ui_.me(), peer_, MessageKind::Image, key, GetTime());
    }, "Photo sent.");
}

void ChatScreen::send()
{
    if(ui_.perform([this]() { ui_.data.chats.send(ui_.me(), peer_, MessageKind::Text, message_, GetTime()); }))
    {
        message_.clear();
    }
}

void ChatScreen::draw(Rectangle content, ScreenManager& screens)
{
    if(!ui_.data.users.visible(ui_.me(), peer_, false))
    {
        Page page(ui_, content, messages_);
        page.text("This conversation is unavailable.");
        return;
    }
    if(!ui_.blockInput)
    {
        for(int i=0;i<ui_.dropped.size();i++)
        {
            image(ui_.dropped[i]);
        }
    }
    const Conversation* chat=ui_.data.chats.conversation(ui_.me(), peer_);
    if(chat!=nullptr && chat->unread(ui_.me())!=0)
    {
        ui_.perform([this]() { ui_.data.chats.seen(ui_.me(), peer_); });
    }
    const Account& peer=ui_.data.users.require(peer_);
    float composer=137;
    {
        Rectangle msgArea={content.x, content.y, content.width, content.height-composer};
        Page page(ui_, msgArea, messages_);
        if(accountRow(page, peer, true))
        {
            openProfile(ui_, screens, peer_);
        }
        if(chat==nullptr)
        {
            page.text("Start the conversation with a message below.");
        }
        if(chat!=nullptr)
        {
            const DynamicArray<Message*>& msgs=chat->messages();
            for(int i=0;i<msgs.size();i++)
            {
                const Message& message=*msgs[i];
                bool mine=message.sender()==ui_.me();
                Rectangle row=page.region(0);
                float width=row.width-26;
                if(width>300.f)
                {
                    width=300.f;
                }
                float x=mine ? row.x+row.width-width : row.x;
                std::string text=message.text();
                float height=0;
                if(message.image().empty())
                {
                    Rectangle measureRect={x+12, 0, width-24, 10000};
                    height=paragraph(text, measureRect, 16, page.palette.text, false)+21;
                }
                else
                {
                    float imgSide=width<208.f ? width : 208.f;
                    height=imgSide+20;
                }
                Rectangle line=page.row(height, 17);
                Rectangle bubble={x, line.y, width, line.height};
                card(bubble, mine ? page.palette.hover : page.palette.surface, page.palette.border);
                if(message.image().empty())
                {
                    Rectangle textRect={bubble.x+12, bubble.y+10, bubble.width-24, bubble.height};
                    paragraph(text, textRect, 16, page.palette.text);
                }
                else if(CheckCollisionRecs(bubble, page.viewport))
                {
                    float side=bubble.height-20;
                    Rectangle imgRect={x+10, bubble.y+10, side, side};
                    if(!ui_.images.draw(ImageFolder::Messages, message.image(), imgRect))
                    {
                        Rectangle failRect={x+12, bubble.y+12, width-24, 22};
                        label("Photo unavailable", failRect, 15, page.palette.muted);
                    }
                }
                std::string info=message.time().label()+(mine ? "  /  "+std::string(message.deliveryLabel()) : "");
                Rectangle infoRect={x+6, bubble.y+bubble.height+3, width-12, 15};
                label(info, infoRect, 12, page.palette.muted);
                if(!text.empty())
                {
                    textLinks(page, screens, text);
                }
            }
        }
    }
    if(chat!=nullptr && chat->latest().id()!=latest_)
    {
        latest_=chat->latest().id();
        messages_.toEnd();
    }
    {
        float y=content.y+content.height-composer;
        const Palette& p=Theme::current().palette();
        DrawLine(static_cast<int>(content.x), static_cast<int>(y), static_cast<int>(content.x+content.width),
                 static_cast<int>(y), paint(p.border));
        Rectangle compArea={content.x, y, content.width, composer};
        Page page(ui_, compArea, compose_, 9);
        bool submit=page.field(message_, "Message @"+peer.username(), 600);
        Rectangle line=page.row(36);
        if(page.button(Page::part(line, 0, 2), "Attach photo"))
        {
            screens.push(new ImagePickerScreen(ui_, onPickImage, this));
        }
        if(page.button(Page::part(line, 1, 2), "Send", true) || submit)
        {
            send();
        }
    }
}
