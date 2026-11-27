#pragma once
#include "FileManager.h"
#include "UserManager.h"
#include "PostManager.h"
#include "ChatManager.h"
#include "GroupManager.h"
#include "NotificationManager.h"
#include "core/Session.h"
#include <functional>

namespace ftg {
class Workspace {
public:
    explicit Workspace(std::filesystem::path data);
    void load(bool demo = true);
    void save() const;
    void eraseAccount(Id id);
    void eraseGroup(Id actor, Id group);
    bool tick(double now);
    void finish(double now);
    std::string exportProfile(Id user) const;
    const std::vector<std::string>& warnings() const { return warnings_; }
    bool seededDemo() const { return seeded_; }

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
    void recover(const std::string& name, const std::function<void()>& load, bool existing);
    void seed();
    void cleanImages() const;
    std::vector<std::string> warnings_;
    bool writable_ = true;
    bool seeded_ = false;
};
}
