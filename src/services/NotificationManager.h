#pragma once
#include "PostManager.h"
#include "core/DynamicArray.h"
#include "models/Notification.h"

class NotificationManager : public EventListener
{
public:
    NotificationManager(const UserManager& users, const PostManager& posts, EventBus& events, Id& next);
    ~NotificationManager();
    NotificationManager(const NotificationManager&)=delete;
    NotificationManager& operator=(const NotificationManager&)=delete;
    void onEvent(const Event& event) override;
    bool visible(Id viewer, const Notification& value) const;
    DynamicArray<const Notification*> list(Id viewer) const;
    int unread(Id viewer) const;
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
    int findIndex(Id id) const;
    const UserManager& users_;
    const PostManager& posts_;
    Id& next_;
    DynamicArray<Notification*> values_;
};
