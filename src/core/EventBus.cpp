#include "EventBus.h"

using namespace std;

EventBus::EventBus(const EventBus& other) {
    if (other.listenerCount > 0) {
        registeredListeners = new Listener[other.listenerCount];
        listenerCount = other.listenerCount;
        listenerCapacity = other.listenerCount;
        for (size_t i = 0; i < listenerCount; ++i) {
            registeredListeners[i] = other.registeredListeners[i];
        }
    }
}

EventBus& EventBus::operator=(const EventBus& other) {
    if (this == &other) {
        return *this;
    }
    Listener* copied = nullptr;
    if (other.listenerCount > 0) {
        copied = new Listener[other.listenerCount];
        for (size_t i = 0; i < other.listenerCount; ++i) {
            copied[i] = other.registeredListeners[i];
        }
    }
    delete[] registeredListeners;
    registeredListeners = copied;
    listenerCount = other.listenerCount;
    listenerCapacity = other.listenerCount;
    return *this;
}

EventBus::EventBus(EventBus&& other) noexcept
    : registeredListeners(other.registeredListeners),
    listenerCount(other.listenerCount),
    listenerCapacity(other.listenerCapacity) {
    other.registeredListeners = nullptr;
    other.listenerCount = 0;
    other.listenerCapacity = 0;
}

EventBus& EventBus::operator=(EventBus&& other) noexcept {
    if (this == &other) {
        return *this;
    }
    delete[] registeredListeners;
    registeredListeners = other.registeredListeners;
    listenerCount = other.listenerCount;
    listenerCapacity = other.listenerCapacity;
    other.registeredListeners = nullptr;
    other.listenerCount = 0;
    other.listenerCapacity = 0;
    return *this;
}

EventBus::~EventBus() {
    delete[] registeredListeners;
}

void EventBus::listen(Listener listenerCallback) {
    if (!listenerCallback) {
        return;
    }
    if (listenerCount == listenerCapacity) {
        size_t newCapacity = listenerCapacity == 0 ? 4 : listenerCapacity * 2;
        Listener* grown = new Listener[newCapacity];
        for (size_t i = 0; i < listenerCount; ++i) {
            grown[i].swap(registeredListeners[i]);
        }
        delete[] registeredListeners;
        registeredListeners = grown;
        listenerCapacity = newCapacity;
    }
    registeredListeners[listenerCount++].swap(listenerCallback);
}

void EventBus::publish(const Event& eventRecord) const {
    for (size_t i = 0; i < listenerCount; ++i) {
        registeredListeners[i](eventRecord);
    }
}