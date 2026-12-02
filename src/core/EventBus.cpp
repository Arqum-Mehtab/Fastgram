#include "EventBus.h"

void EventBus::listen(EventListener* listener)
{
    if(listener!=nullptr)
    {
        listeners_.push_back(listener);
    }
}

void EventBus::publish(const Event& event) const
{
    for(int i=0;i<listeners_.size();i++)
    {
        listeners_[i]->onEvent(event);
    }
}
