#include "FollowNotification.h"

EventKind FollowNotification::kind() const
{
    return EventKind::Follow;
}

Destination FollowNotification::destination() const
{
    return Destination::Profile;
}

const char* FollowNotification::verb() const
{
    return "started following you";
}

const char* FollowNotification::symbol() const
{
    return "+";
}
