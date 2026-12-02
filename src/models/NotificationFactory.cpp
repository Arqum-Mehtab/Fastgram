#include "NotificationFactory.h"
#include "LikeNotification.h"
#include "CommentNotification.h"
#include "ReplyNotification.h"
#include "FollowNotification.h"
#include "RequestNotification.h"
#include "AcceptedNotification.h"
#include "NoticeNotification.h"
#include "MessageNotification.h"
#include "core/Error.h"

Notification* NotificationFactory::make(EventKind kind)
{
    switch(kind)
    {
    case EventKind::Like:
        return new LikeNotification();
    case EventKind::Comment:
        return new CommentNotification();
    case EventKind::Reply:
        return new ReplyNotification();
    case EventKind::Follow:
        return new FollowNotification();
    case EventKind::Request:
        return new RequestNotification();
    case EventKind::Accepted:
        return new AcceptedNotification();
    case EventKind::Notice:
        return new NoticeNotification();
    case EventKind::Message:
        return new MessageNotification();
    case EventKind::Activity:
        break;
    }
    throw DataError("Unknown notification type tag");
}
