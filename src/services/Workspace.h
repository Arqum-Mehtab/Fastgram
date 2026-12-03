#pragma once
#include "FileManager.h"
#include "UserManager.h"
#include "PostManager.h"
#include "ChatManager.h"
#include "GroupManager.h"
#include "NotificationManager.h"
#include "core/DynamicArray.h"
#include "core/Session.h"
#include <string>

class Workspace : public EventListener
{
public:
    explicit Workspace(const std::string& data);
    void onEvent(const Event& event) override;
    void load(bool demo=true);
    void save() const;
    void eraseAccount(Id id);
    void eraseGroup(Id actor, Id group);
    bool tick(double now);
    void finish(double now);
    std::string exportProfile(Id user) const;
    const DynamicArray<std::string>& warnings() const
    {
        return warnings_;
    }
    bool seededDemo() const
    {
        return seeded_;
    }

    FileManager files;
    Settings settings;
    EventBus events;
    Session session;
    UserManager users;
    PostManager posts;
    ChatManager chats;
    NotificationManager notifications;
    GroupManager groups;
private:
    typedef void (*LoadStepFn)(Workspace* ws);
    void recover(const std::string& name, LoadStepFn step, bool existing);
    void seed();
    void cleanImages() const;
    DynamicArray<std::string> warnings_;
    bool writable_=true;
    bool seeded_=false;
};
