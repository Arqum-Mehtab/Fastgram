#pragma once
#include "Message.h"
#include <memory>
#include <vector>
namespace ftg {
class Conversation {
public:
    void add(std::unique_ptr<Message> message);
    const Message& latest() const;
    std::size_t unread(Id person) const;
    bool markSeen(Id person);
    const auto& messages() const { return messages_; }
private:
    std::vector<std::unique_ptr<Message>> messages_;
};
}
