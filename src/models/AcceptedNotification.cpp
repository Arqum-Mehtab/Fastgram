#include "AcceptedNotification.h"

EventKind AcceptedNotification::kind() const
{
    return EventKind::Accepted;
}

Destination AcceptedNotification::destination() const
{
    return Destination::Profile;
}

const char* AcceptedNotification::verb() const
{
    return "accepted your follow request";
}

const char* AcceptedNotification::symbol() const
{
    return "+";
}
