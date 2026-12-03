#pragma once
#include "DynamicArray.h"
#include "Serializable.h"
#include <string>

enum class EventKind : unsigned char
{
    Activity=0,
    Like,
    Comment,
    Reply,
    Follow,
    Request,
    Accepted,
    Notice,
    Message
};

struct Event
{
    EventKind kind=EventKind::Activity;
    Id actor=0;
    Id receiver=0;
    Id post=0;
    Id subject=0;
    std::string action="";
};

class EventListener
{
public:
    virtual ~EventListener() {}
    virtual void onEvent(const Event& event)=0;
};

class EventBus
{
public:
    void listen(EventListener* listener);
    void publish(const Event& event) const;
private:
    DynamicArray<EventListener*> listeners_;
};
