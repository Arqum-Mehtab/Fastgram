#include "Conversation.h"
#include <algorithm>
namespace ftg {
void Conversation::add(std::unique_ptr<Message> message) { messages_.push_back(std::move(message)); }
const Message& Conversation::latest() const { return *messages_.back(); }
std::size_t Conversation::unread(Id person) const {
    return static_cast<std::size_t>(std::count_if(messages_.begin(), messages_.end(), [=](const auto& item) {
        return item->recipient() == person && item->delivery() != Delivery::Seen;
    }));
}
bool Conversation::markSeen(Id person) {
    bool changed = false;
    for (auto& message : messages_) if (message->recipient() == person) changed = message->see() || changed;
    return changed;
}
}
