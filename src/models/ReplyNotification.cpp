#include "ReplyNotification.h"

EventKind ReplyNotification::kind() const
{
    return EventKind::Reply;
}

Destination ReplyNotification::destination() const
{
    return Destination::Post;
}

const char* ReplyNotification::verb() const
{
    return "replied to a comment";
}

const char* ReplyNotification::symbol() const
{
    return ">";
}
