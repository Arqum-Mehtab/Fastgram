#include "Conversation.h"

Conversation::~Conversation()
{
    for(int i=0;i<messages_.size();i++)
    {
        delete messages_[i];
    }
}

void Conversation::add(Message* message)
{
    if(message!=nullptr)
    {
        messages_.push_back(message);
    }
}

const Message& Conversation::latest() const
{
    return *messages_.back();
}

int Conversation::unread(Id person) const
{
    int count=0;
    for(int i=0;i<messages_.size();i++)
    {
        if(messages_[i]->recipient()==person && messages_[i]->delivery()!=Delivery::Seen)
        {
            count++;
        }
    }
    return count;
}

bool Conversation::markSeen(Id person)
{
    bool changed=false;
    for(int i=0;i<messages_.size();i++)
    {
        if(messages_[i]->recipient()==person)
        {
            if(messages_[i]->see())
            {
                changed=true;
            }
        }
    }
    return changed;
}
