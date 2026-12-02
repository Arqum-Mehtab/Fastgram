#pragma once
#include "Notification.h"

class NotificationFactory
{
public:
    static Notification* make(EventKind kind);
};
