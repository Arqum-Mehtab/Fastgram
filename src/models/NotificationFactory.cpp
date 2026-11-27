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
namespace ftg {
std::unique_ptr<Notification> NotificationFactory::make(EventKind kind) {
    switch (kind) {
    case EventKind::Like: return std::make_unique<LikeNotification>();
    case EventKind::Comment: return std::make_unique<CommentNotification>();
    case EventKind::Reply: return std::make_unique<ReplyNotification>();
    case EventKind::Follow: return std::make_unique<FollowNotification>();
    case EventKind::Request: return std::make_unique<RequestNotification>();
    case EventKind::Accepted: return std::make_unique<AcceptedNotification>();
    case EventKind::Notice: return std::make_unique<NoticeNotification>();
    case EventKind::Message: return std::make_unique<MessageNotification>();
    case EventKind::Activity: break;
    }
    throw DataError("Unknown notification type tag");
}
}
