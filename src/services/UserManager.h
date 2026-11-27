#pragma once
#include "core/EventBus.h"
#include "models/Account.h"
#include "models/Relationship.h"
#include <map>
#include <memory>
#include <vector>

namespace ftg {
class FileManager;
class UserManager {
public:
    UserManager(EventBus& events, Id& next) : events_(events), next_(next) {}
    Id create(AccountType type, std::string_view user, std::string_view display, std::string_view password, std::string_view roll = {});
    Id login(std::string_view user, std::string_view password) const;
    Account* get(Id id);
    const Account* get(Id id) const;
    const Account& require(Id id) const;
    const Account* named(std::string_view username) const;
    const std::map<Id, std::unique_ptr<Account>>& all() const { return accounts_; }
    void edit(Id id, std::string_view display, std::string_view bio, std::string_view avatar, bool privacy);
    void follow(Id from, Id target);
    void answer(Id owner, Id requester, bool accept);
    void toggle(Id from, Id target, Relation kind);
    bool has(Id from, Id target, Relation kind) const;
    bool blocked(Id a, Id b) const;
    bool visible(Id viewer, Id subject, bool content) const;
    bool commentVisible(Id viewer, Id author, Id owner) const;
    std::vector<Id> connected(Id owner, bool followers) const;
    std::vector<Id> requests(Id owner) const;
    void erase(Id id);
    void loadAccounts(const FileManager& files);
    void loadRelations(const FileManager& files);
    void loadIndex(const FileManager& files);
    void save(const FileManager& files) const;
private:
    void dropFollows(Id a, Id b);
    EventBus& events_;
    Id& next_;
    std::map<Id, std::unique_ptr<Account>> accounts_;
    std::map<std::string, Id> index_;
    std::vector<Relationship> relations_;
};
}
