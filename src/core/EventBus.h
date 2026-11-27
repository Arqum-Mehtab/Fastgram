#pragma once
#include "Serializable.h"
#include <functional>
#include <vector>

namespace ftg {
enum class EventKind : std::uint8_t { Activity = 0, Like, Comment, Reply, Follow, Request, Accepted, Notice, Message };
struct Event {
    EventKind kind;
    Id actor, receiver = 0, post = 0, subject = 0;
    std::string action;
};
class EventBus {
public:
    using Listener = std::function<void(const Event&)>;
    void listen(Listener listener);
    void publish(const Event& event) const;
private:
    std::vector<Listener> listeners_;
};
}
