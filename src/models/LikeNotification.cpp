#include "LikeNotification.h"

EventKind LikeNotification::kind() const
{
    return EventKind::Like;
}

Destination LikeNotification::destination() const
{
    return Destination::Post;
}

const char* LikeNotification::verb() const
{
    return "liked your post or comment";
}

const char* LikeNotification::symbol() const
{
    return "+";
}
