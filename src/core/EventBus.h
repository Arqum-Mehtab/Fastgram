#pragma once
#include "Serializable.h"
#include <cstddef>
#include <cstdint>
#include <string>

using namespace std;

enum class EventKind : uint8_t {
    Activity = 0,
    Like,
    Comment,
    Reply,
    Follow,
    Request,
    Accepted,
    Notice,
    Message
};

struct Event {
    EventKind kind;
    Id actor;
    Id receiver = 0;
    Id post = 0;
    Id subject = 0;
    string action;
};

class EventBus {
public:
    class Listener {
    public:
        Listener() = default;
        Listener(nullptr_t) noexcept {}

        template <typename Callable>
        Listener(Callable callable)
            : target(new Model<Callable>(callable)) {
        }

        Listener(const Listener& other)
            : target(other.target ? other.target->clone() : nullptr) {
        }

        Listener& operator=(const Listener& other) {
            if (this != &other) {
                Concept* copied = other.target ? other.target->clone() : nullptr;
                delete target;
                target = copied;
            }
            return *this;
        }

        Listener(Listener&& other) noexcept : target(other.target) {
            other.target = nullptr;
        }

        Listener& operator=(Listener&& other) noexcept {
            if (this != &other) {
                delete target;
                target = other.target;
                other.target = nullptr;
            }
            return *this;
        }

        ~Listener() {
            delete target;
        }

        void swap(Listener& other) noexcept {
            Concept* temp = target;
            target = other.target;
            other.target = temp;
        }

        explicit operator bool() const noexcept {
            return target != nullptr;
        }

        void operator()(const Event& eventRecord) const {
            if (target) {
                target->invoke(eventRecord);
            }
        }

    private:
        struct Concept {
            virtual ~Concept() = default;
            virtual void invoke(const Event& eventRecord) const = 0;
            virtual Concept* clone() const = 0;
        };

        template <typename Callable>
        struct Model final : Concept {
            Callable fn;

            explicit Model(Callable f) : fn(f) {}

            void invoke(const Event& eventRecord) const override {
                fn(eventRecord);
            }

            Concept* clone() const override {
                return new Model<Callable>(fn);
            }
        };

        Concept* target = nullptr;
    };

    EventBus() = default;
    EventBus(const EventBus& other);
    EventBus& operator=(const EventBus& other);
    EventBus(EventBus&& other) noexcept;
    EventBus& operator=(EventBus&& other) noexcept;
    ~EventBus();

    void listen(Listener listenerCallback);
    void publish(const Event& eventRecord) const;

private:
    Listener* registeredListeners = nullptr;
    size_t listenerCount = 0;
    size_t listenerCapacity = 0;
};