#pragma once
#include "PostManager.h"
#include "models/Notification.h"

namespace ftg {
class NotificationManager {
public:
    NotificationManager(const UserManager& users, const PostManager& posts, EventBus& events, Id& next);
    bool visible(Id viewer, const Notification& value) const;
    std::vector<const Notification*> list(Id viewer) const;
    std::size_t unread(Id viewer) const;
    void read(Id viewer, Id id);
    void readAll(Id viewer);
    void clear(Id viewer);
    void removeAccount(Id id);
    void removePost(Id id);
    void load(const FileManager& files);
    void save(const FileManager& files) const;
private:
    void hear(const Event& event);
    void add(const Event& event, Id recipient);
    const UserManager& users_;
    const PostManager& posts_;
    Id& next_;
    std::map<Id, std::unique_ptr<Notification>> values_;
};
}
