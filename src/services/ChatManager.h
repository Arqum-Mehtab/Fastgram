#pragma once
#include "UserManager.h"
#include "core/DynamicArray.h"
#include "models/Conversation.h"
#include <string>

struct ChatEntry
{
    Id first=0;
    Id second=0;
    Conversation* conversation=nullptr;
};

struct MessageRef
{
    Id id=0;
    Message* message=nullptr;
};

struct MessageTimer
{
    Id id=0;
    double time=0.0;
};

struct InboxEntry
{
    Id peer=0;
    const Conversation* conversation=nullptr;
};

class ChatManager
{
public:
    ChatManager(const UserManager& users, EventBus& events, Id& next);
    ~ChatManager();
    ChatManager(const ChatManager&)=delete;
    ChatManager& operator=(const ChatManager&)=delete;
    Id send(Id from, Id to, MessageKind kind, const std::string& value, double now);
    bool advance(double now);
    bool seen(Id viewer, Id peer);
    const Conversation* conversation(Id viewer, Id peer) const;
    DynamicArray<InboxEntry> inbox(Id viewer) const;
    const DynamicArray<ChatEntry>& all() const
    {
        return chats_;
    }
    void removeAccount(Id person);
    void load(const FileManager& files);
    void save(const FileManager& files) const;
private:
    static void makeKey(Id a, Id b, Id& low, Id& high);
    int findChatIndex(Id a, Id b) const;
    Message* findMessage(Id id) const;
    void clearChats();
    Id insert(Id from, Id to, MessageKind kind, const std::string& value, double now, Id reply=0);
    const UserManager& users_;
    EventBus& events_;
    Id& next_;
    DynamicArray<ChatEntry> chats_;
    DynamicArray<MessageRef> messages_;
    DynamicArray<MessageTimer> delivery_;
    DynamicArray<MessageTimer> bot_;
};
