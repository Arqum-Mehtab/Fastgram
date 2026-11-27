#pragma once
#include "Notification.h"
#include <memory>
namespace ftg {
class NotificationFactory {
public:
    static std::unique_ptr<Notification> make(EventKind kind);
};
}
