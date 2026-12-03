#include "PostDetailScreen.h"
#include "ScreenManager.h"
#include "ui/Navigation.h"

struct UndoDeleteContext
{
    UiContext* ui=nullptr;
    Id me=0;
    Id post=0;
};

struct DeletePostModalContext
{
    UiContext* ui=nullptr;
    ScreenManager* screens=nullptr;
    Id me=0;
    Id post=0;
};

struct DeleteCommentContext
{
    UiContext* ui=nullptr;
    Id id=0;
};

static UndoDeleteContext gUndoDeleteCtx;
static DeletePostModalContext gDeletePostCtx;
static DeleteCommentContext gDeleteCommentCtx;

static void onUndoDeletePost(void* ctx)
{
    UndoDeleteContext* c=static_cast<UndoDeleteContext*>(ctx);
    c->ui->perform([=]() { c->ui->data.posts.undo(c->me, c->post, GetTime()); }, "Post restored.");
}

static void onConfirmDeletePost(void* ctx)
{
    DeletePostModalContext* c=static_cast<DeletePostModalContext*>(ctx);
    if(!c->ui->perform([=]() { c->ui->data.posts.erase(c->me, c->post, GetTime()); }))
    {
        return;
    }
    gUndoDeleteCtx.ui=c->ui;
    gUndoDeleteCtx.me=c->me;
    gUndoDeleteCtx.post=c->post;
    c->ui->toast.show("Post deleted.", 5, onUndoDeletePost, &gUndoDeleteCtx);
    c->screens->back();
}

static void onConfirmDeleteComment(void* ctx)
{
    DeleteCommentContext* c=static_cast<DeleteCommentContext*>(ctx);
    c->ui->perform([=]() { c->ui->data.posts.deleteComment(c->ui->me(), c->id); }, "Comment deleted.");
}

PostDetailScreen::PostDetailScreen(UiContext& ui, Id post)
    : ScrollScreen(ui, "Post"), post_(post)
{
}

void PostDetailScreen::render(Page& page, ScreenManager& screens)
{
    const Post* post=ui_.data.posts.get(post_);
    Id me=ui_.me();
    if(post==nullptr || !ui_.data.posts.visible(me, *post))
    {
        page.text("This post is unavailable.");
        return;
    }
    card_.draw(page, screens, *post, true);
    if(post->canClaim(me) && page.button("Mark claimed"))
    {
        ui_.perform([&]() { ui_.data.posts.claim(me, post_); }, "Item marked claimed.");
    }
    if(post->author()==me)
    {
        if(!editing_ && page.button("Edit caption"))
        {
            caption_=post->caption();
            editing_=true;
        }
        if(editing_)
        {
            page.field(caption_, "Caption", 200);
            Rectangle actions=page.row(36);
            if(page.button(Page::part(actions, 0, 2), "Cancel"))
            {
                editing_=false;
            }
            if(page.button(Page::part(actions, 1, 2), "Save caption", true) &&
                ui_.perform([&]() { ui_.data.posts.edit(me, post_, caption_); }, "Caption updated."))
            {
                editing_=false;
            }
        }
    }
    if(ui_.data.posts.mayDelete(me, *post) && page.button("Delete post"))
    {
        gDeletePostCtx.ui=&ui_;
        gDeletePostCtx.screens=&screens;
        gDeletePostCtx.me=me;
        gDeletePostCtx.post=post_;
        ui_.modal.open("Delete this post?", "You can restore it for five seconds after deletion.",
            onConfirmDeletePost, &gDeletePostCtx);
    }
    page.heading("Comments", 23);
    if(replyingTo_!=0)
    {
        const Comment* reply=ui_.data.posts.comment(replyingTo_);
        if(reply==nullptr)
        {
            replyingTo_=0;
        }
        else
        {
            page.text("Replying to @"+ui_.data.users.require(reply->author()).username(), 14);
            if(page.button("Cancel reply"))
            {
                replyingTo_=0;
            }
        }
    }
    commentAt_=page.region(0).y-page.viewport.y+scroll_.offset();
    bool enter=page.field(comment_, replyingTo_!=0 ? "Write a reply" : "Write a comment", 300);
    if((page.button(replyingTo_!=0 ? "Send reply" : "Add comment", true) || enter) &&
        ui_.perform([&]() { ui_.data.posts.addComment(me, post_, replyingTo_, comment_); }, "Comment sent."))
    {
        comment_.clear();
        int idx=collapsed_.findIndex(replyingTo_);
        if(idx!=-1)
        {
            collapsed_.eraseAt(idx);
        }
        replyingTo_=0;
    }
    thread(page, screens, 0, 0);
}

void PostDetailScreen::thread(Page& page, ScreenManager& screens, Id parent, int depth)
{
    DynamicArray<const Comment*> list=ui_.data.posts.replies(ui_.me(), post_, parent);
    for(int i=0;i<list.size();i++)
    {
        const Comment* item=list[i];
        Id id=item->id();
        const Account& person=ui_.data.users.require(item->author());
        Rectangle header=page.row(29, 3);
        int clampedDepth=depth>6 ? 6 : depth;
        float inset=static_cast<float>(clampedDepth)*10.f;
        header.x+=inset;
        header.width-=inset;
        if(page.button(header, "@"+person.username()+"  /  "+item->time().label()))
        {
            openProfile(ui_, screens, person.id());
        }
        Rectangle bounds=page.region(10000);
        bounds.x+=inset;
        bounds.width-=inset;
        page.space(paragraph(item->text(), bounds, 16, page.palette.text)+6);
        textLinks(page, screens, item->text());
        Rectangle bar=page.row(31, 5);
        bool liked=item->liked(ui_.me());
        if(page.button(Page::part(bar, 0, 3), (liked ? "Liked " : "Like ")+std::to_string(item->likeCount()), liked))
        {
            ui_.perform([&]() { ui_.data.posts.likeComment(ui_.me(), id, !liked); });
        }
        if(page.button(Page::part(bar, 1, 3), "Reply"))
        {
            replyingTo_=id;
            scroll_.jump(commentAt_-45);
            ui_.focus=&comment_;
        }
        if(item->author()==ui_.me() && page.button(Page::part(bar, 2, 3), "Delete"))
        {
            gDeleteCommentCtx.ui=&ui_;
            gDeleteCommentCtx.id=id;
            ui_.modal.open("Delete comment?", "Replies stay in the discussion.",
                onConfirmDeleteComment, &gDeleteCommentCtx);
        }
        if(!ui_.data.posts.replies(ui_.me(), post_, id).empty())
        {
            bool isCollapsed=collapsed_.contains(id);
            if(page.button(isCollapsed ? "Show replies" : "Collapse replies"))
            {
                int idx=collapsed_.findIndex(id);
                if(idx!=-1)
                {
                    collapsed_.eraseAt(idx);
                }
                else
                {
                    collapsed_.push_back(id);
                }
            }
            if(!collapsed_.contains(id))
            {
                thread(page, screens, id, depth+1);
            }
        }
        page.space(8);
    }
}
