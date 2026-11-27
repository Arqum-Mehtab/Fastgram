#pragma once
#include "UserManager.h"
#include "models/Conversation.h"

namespace ftg {
class ChatManager {
public:
    ChatManager(const UserManager& users, EventBus& events, Id& next);
    Id send(Id from, Id to, MessageKind kind, std::string_view value, double now);
    bool advance(double now);
    bool seen(Id viewer, Id peer);
    const Conversation* conversation(Id viewer, Id peer) const;
    std::vector<std::pair<Id, const Conversation*>> inbox(Id viewer) const;
    const auto& all() const { return chats_; }
    void removeAccount(Id person);
    void load(const FileManager& files);
    void save(const FileManager& files) const;
private:
    static std::pair<Id, Id> key(Id a, Id b);
    Id insert(Id from, Id to, MessageKind kind, std::string_view value, double now, Id reply = 0);
    const UserManager& users_;
    EventBus& events_;
    Id& next_;
    std::map<std::pair<Id, Id>, Conversation> chats_;
    std::map<Id, Message*> messages_;
    std::map<Id, double> delivery_, bot_;
};
}
