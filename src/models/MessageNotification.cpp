#include "MessageNotification.h"

EventKind MessageNotification::kind() const
{
    return EventKind::Message;
}

Destination MessageNotification::destination() const
{
    return Destination::Chat;
}

const char* MessageNotification::verb() const
{
    return "sent you a message";
}

const char* MessageNotification::symbol() const
{
    return ">";
}
