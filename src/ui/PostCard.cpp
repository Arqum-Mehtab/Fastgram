#include "PostCard.h"
#include "Navigation.h"
#include "ui/screens/PostDetailScreen.h"
#include "ui/widgets/Avatar.h"

int& PostCard::positionFor(Id post)
{
    for(int i=0;i<positions_.size();i++)
    {
        if(positions_[i].post==post)
        {
            return positions_[i].index;
        }
    }
    PostPosition entry;
    entry.post=post;
    entry.index=0;
    positions_.push_back(entry);
    return positions_.back().index;
}

void PostCard::thumbnail(Page& page, Rectangle area, const Post& post, int selected)
{
    if(!post.images().empty() && page.ui.images.draw(ImageFolder::Posts, post.images()[selected], area))
    {
        return;
    }
    card(area, page.palette.input, page.palette.border);
    float padding=area.width/8;
    if(padding>13.f)
    {
        padding=13.f;
    }
    Rectangle kindRect={area.x+padding, area.y+padding, area.width-2*padding, 18};
    label(post.kind(), kindRect, 13, page.palette.accent);
    std::string body=post.images().empty() ? (post.title().empty() ? post.caption() : post.title()) : "Image unavailable";
    Rectangle bodyRect={area.x+padding, area.y+padding+23, area.width-2*padding, area.height-padding-28};
    paragraph(body, bodyRect, area.width>180 ? 20 : 14, page.palette.text);
}

void PostCard::tile(Page& page, ScreenManager& screens, Rectangle area, const Post& post)
{
    if(!CheckCollisionRecs(page.viewport, area))
    {
        return;
    }
    thumbnail(page, area, post, 0);
    if(page.interactive(area))
    {
        SetMouseCursor(MOUSE_CURSOR_POINTING_HAND);
        DrawRectangleLinesEx(area, 2, paint(page.palette.accent));
        if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
        {
            screens.push(new PostDetailScreen(page.ui, post.id()));
        }
    }
}

void PostCard::draw(Page& page, ScreenManager& screens, const Post& post, bool detail)
{
    const Account& user=page.ui.data.users.require(post.author());
    Rectangle header=page.row(55, 9);
    card(header, page.palette.surface, page.palette.border);
    Rectangle avRect={header.x+8, header.y+7, 41, 41};
    Avatar(avRect, user.display()).draw();
    if(!user.avatar().empty())
    {
        page.ui.images.draw(ImageFolder::Avatars, user.avatar(), avRect);
    }
    Rectangle author={header.x+58, header.y+7, header.width-60, 25};
    label(user.display()+"  @"+user.username(), author, 17, page.palette.text);
    Rectangle meta={author.x, header.y+32, author.width, 15};
    label(std::string(post.kind())+"  /  "+post.time().label(), meta, 13, page.palette.muted);
    if(page.interactive(header))
    {
        SetMouseCursor(MOUSE_CURSOR_POINTING_HAND);
        if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
        {
            openProfile(page.ui, screens, user.id());
        }
    }
    if(!post.title().empty())
    {
        page.heading(post.title(), 23);
    }
    if(!post.state().empty())
    {
        page.text(post.state(), 15);
    }
    if(!post.images().empty())
    {
        Id i=post.id();
        int& shown=positionFor(i);
        int imgCount=post.images().size();
        if(shown>=imgCount)
        {
            shown=imgCount-1;
        }
        Rectangle area=page.row(header.width);
        if(CheckCollisionRecs(page.viewport, area))
        {
            thumbnail(page, area, post, shown);
        }
        double now=GetTime();
        if(page.interactive(area))
        {
            SetMouseCursor(MOUSE_CURSOR_POINTING_HAND);
            if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
            {
                if(lastClick_==i && now-clickTime_<=.32)
                {
                    page.ui.perform([&]() { page.ui.data.posts.like(page.ui.me(), i, true); });
                    lastClick_=0;
                }
                else
                {
                    lastClick_=i;
                    clickTime_=now;
                }
            }
        }
        if(lastClick_==i && now-clickTime_>.32)
        {
            lastClick_=0;
            if(!detail && now-clickTime_<.70)
            {
                screens.push(new PostDetailScreen(page.ui, i));
            }
        }
        if(imgCount>1)
        {
            Rectangle controls=page.row(33);
            if(page.button(Page::part(controls, 0, 3), "<"))
            {
                shown=(shown+imgCount-1)%imgCount;
            }
            Rectangle center=Page::part(controls, 1, 3);
            float start=center.x+center.width/2-6.f*static_cast<float>(imgCount-1);
            for(int index=0;index<imgCount;index++)
            {
                float x=start+static_cast<float>(index)*12.f;
                Rectangle dotHit={x-6.f, center.y, 12.f, center.height};
                if(page.interactive(dotHit))
                {
                    SetMouseCursor(MOUSE_CURSOR_POINTING_HAND);
                    if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
                    {
                        shown=index;
                    }
                }
                Vector2 dotPos={x, center.y+16};
                DrawCircleV(dotPos, index==shown ? 4.f : 3.f,
                            paint(index==shown ? page.palette.accent : page.palette.border));
            }
            if(page.button(Page::part(controls, 2, 3), ">"))
            {
                shown=(shown+1)%imgCount;
            }
        }
    }
    if(!post.caption().empty())
    {
        Rectangle start=page.region(0);
        page.text(post.caption(), 17, false);
        Rectangle end=page.region(0);
        Rectangle capHit={start.x, start.y, start.width, end.y-start.y};
        if(!detail && page.interactive(capHit))
        {
            SetMouseCursor(MOUSE_CURSOR_POINTING_HAND);
            if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
            {
                screens.push(new PostDetailScreen(page.ui, post.id()));
            }
        }
        textLinks(page, screens, post.caption());
    }
    Id me=page.ui.me();
    Id id=post.id();
    for(int i=0;i<post.options().size();i++)
    {
        std::string option=post.options()[i]+"   "+std::to_string(post.votes(i));
        Rectangle area=page.row(38);
        if(post.voted(me))
        {
            card(area, page.palette.input, page.palette.border);
            Rectangle optRect={area.x+10, area.y+10, area.width-20, area.height};
            label(option, optRect, 16, page.palette.text);
        }
        else if(page.button(area, option))
        {
            page.ui.perform([&]() { page.ui.data.posts.vote(me, id, i); }, "Vote recorded.");
        }
    }
    Rectangle interactions=page.row(36, 20);
    bool liked=post.liked(me);
    if(page.button(Page::part(interactions, 0, 2), (liked ? "Liked" : "Like")+std::string("  ")+
                    std::to_string(post.likeCount()), liked))
    {
        page.ui.perform([&]() { page.ui.data.posts.like(me, id, !liked); });
    }
    int comments=page.ui.data.posts.commentCount(me, id);
    if(detail)
    {
        Rectangle box=Page::part(interactions, 1, 2);
        Rectangle lbl={box.x+8, box.y+10, box.width-14, 20};
        label(std::to_string(comments)+" comments", lbl, 15, page.palette.muted);
    }
    else if(page.button(Page::part(interactions, 1, 2), "Comments "+std::to_string(comments)))
    {
        screens.push(new PostDetailScreen(page.ui, id));
    }
}
