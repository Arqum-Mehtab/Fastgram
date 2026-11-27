#include "NotificationManager.h"
#include "FileManager.h"
#include "core/Error.h"
#include "models/NotificationFactory.h"
#include <algorithm>

namespace ftg {
NotificationManager::NotificationManager(const UserManager& users, const PostManager& posts, EventBus& events, Id& next)
    : users_(users), posts_(posts), next_(next) {
    events.listen([this](const Event& event) { hear(event); });
}
bool NotificationManager::visible(Id viewer, const Notification& value) const {
    if (value.recipient() != viewer || !users_.visible(viewer, value.actor(), false)) return false;
    if (value.kind() == EventKind::Request && !users_.has(value.actor(), viewer, Relation::Pending)) return false;
    if (value.post()) {
        const auto* post = posts_.get(value.post());
        if (!post || !posts_.visible(viewer, *post)) return false;
        if (value.kind() == EventKind::Comment || value.kind() == EventKind::Reply || value.kind() == EventKind::Like) {
            if (value.subject()) {
                const auto* comment = posts_.comment(value.subject());
                if (!comment || !users_.commentVisible(viewer, comment->author(), post->author())) return false;
            }
        }
    }
    return true;
}
void NotificationManager::hear(const Event& event) {
    if (event.action == "comment.deleted") {
        for (auto it = values_.begin(); it != values_.end();) {
            const auto& value = *it->second;
            if (value.post() == event.post && value.subject() == event.subject) it = values_.erase(it);
            else ++it;
        }
    }
    if (event.kind == EventKind::Activity) return;
    if (event.kind == EventKind::Notice) {
        for (const auto& user : users_.all()) if (user.second->allowsPasswordLogin()) add(event, user.first);
    } else add(event, event.receiver);
}
void NotificationManager::add(const Event& event, Id recipient) {
    if (!recipient || event.actor == recipient || next_ == UINT32_MAX) return;
    auto item = NotificationFactory::make(event.kind);
    item->initialize(next_, event, recipient);
    if (visible(recipient, *item)) {
        values_.emplace(next_, std::move(item));
        ++next_;
    }
}
std::vector<const Notification*> NotificationManager::list(Id viewer) const {
    std::vector<const Notification*> result;
    for (auto it = values_.rbegin(); it != values_.rend(); ++it) if (visible(viewer, *it->second)) result.push_back(it->second.get());
    return result;
}
std::size_t NotificationManager::unread(Id viewer) const {
    const auto notifications = list(viewer);
    return static_cast<std::size_t>(std::count_if(notifications.begin(), notifications.end(),
        [](const Notification* value) { return !value->readAlready(); }));
}
void NotificationManager::read(Id viewer, Id id) {
    const auto found = values_.find(id);
    if (found == values_.end() || !visible(viewer, *found->second)) throw RuleError("This notification is unavailable.");
    found->second->markRead();
}
void NotificationManager::readAll(Id viewer) {
    for (auto& item : values_) if (item.second->recipient() == viewer) item.second->markRead();
}
void NotificationManager::clear(Id viewer) {
    for (auto it = values_.begin(); it != values_.end();) {
        if (it->second->recipient() == viewer) it = values_.erase(it); else ++it;
    }
}
void NotificationManager::removeAccount(Id id) {
    for (auto it = values_.begin(); it != values_.end();) {
        if (it->second->recipient() == id || it->second->actor() == id) it = values_.erase(it); else ++it;
    }
}
void NotificationManager::removePost(Id id) {
    for (auto it = values_.begin(); it != values_.end();) {
        if (it->second->post() == id) it = values_.erase(it); else ++it;
    }
}
void NotificationManager::load(const FileManager& files) {
    decltype(values_) loaded;
    auto next = next_;
    files.readRecords("notifications.dat", [&](std::uint8_t tag, Reader& in) {
        auto item = NotificationFactory::make(static_cast<EventKind>(tag));
        item->read(in);
        const auto id = item->id();
        if (id == UINT32_MAX) throw DataError("Invalid notification ID");
        next = std::max(next, id + 1);
        if (!users_.get(item->actor()) || !users_.get(item->recipient()) ||
            (item->post() && !posts_.get(item->post())) ||
            (item->post() && item->subject() && !posts_.comment(item->subject()))) return;
        if (!loaded.emplace(id, std::move(item)).second) throw DataError("Duplicate notification ID");
    });
    values_ = std::move(loaded);
    next_ = next;
}
void NotificationManager::save(const FileManager& files) const {
    std::vector<const Serializable*> records;
    for (const auto& item : values_) {
        if ((!item.second->post() || posts_.get(item.second->post())) &&
            (!item.second->post() || !item.second->subject() || posts_.comment(item.second->subject())))
            records.push_back(item.second.get());
    }
    files.writeRecords("notifications.dat", records);
}
}
