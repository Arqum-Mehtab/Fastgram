#pragma once
#include "Notification.h"

class AcceptedNotification final : public Notification
{
public:
    EventKind kind() const override;
    Destination destination() const override;
    const char* verb() const override;
    const char* symbol() const override;
};
