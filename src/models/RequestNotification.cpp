#include "RequestNotification.h"

EventKind RequestNotification::kind() const
{
    return EventKind::Request;
}

Destination RequestNotification::destination() const
{
    return Destination::Profile;
}

const char* RequestNotification::verb() const
{
    return "requested to follow you";
}

const char* RequestNotification::symbol() const
{
    return "?";
}
