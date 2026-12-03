#include "NoticeNotification.h"

EventKind NoticeNotification::kind() const
{
    return EventKind::Notice;
}

Destination NoticeNotification::destination() const
{
    return Destination::Post;
}

const char* NoticeNotification::verb() const
{
    return "published a campus notice";
}

const char* NoticeNotification::symbol() const
{
    return "!";
}
