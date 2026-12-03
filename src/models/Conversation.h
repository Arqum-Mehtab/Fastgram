#pragma once
#include "Message.h"
#include "core/DynamicArray.h"

class Conversation
{
public:
    Conversation()=default;
    ~Conversation();
    Conversation(const Conversation&)=delete;
    Conversation& operator=(const Conversation&)=delete;
    void add(Message* message);
    const Message& latest() const;
    int unread(Id person) const;
    bool markSeen(Id person);
    const DynamicArray<Message*>& messages() const
    {
        return messages_;
    }
private:
    DynamicArray<Message*> messages_;
};
