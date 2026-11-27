#include "EventBus.h"
#include <utility>
namespace ftg {
void EventBus::listen(Listener listener) { listeners_.push_back(std::move(listener)); }
void EventBus::publish(const Event& event) const { for (const auto& listener : listeners_) listener(event); }
}
