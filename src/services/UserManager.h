#pragma once
#include "core/EventBus.h"
#include "models/Account.h"
#include "models/Relationship.h"
#include <cstddef>
#include <string>
#include <string_view>

using namespace std;

struct AccountEntry {
    Id accountId = 0;
    Account* account = nullptr;
};

struct UsernameIndexEntry {
    string username;
    Id accountId = 0;
};

class FileManager;

class UserManager {
public:
    UserManager(EventBus& events, Id& next) : events_(events), next_(next) {}
    ~UserManager();
    UserManager(const UserManager& otherManager);
    UserManager& operator=(const UserManager& otherManager);

    Id create(AccountType type, string_view user, string_view display, string_view password, string_view roll = {});
    Id login(string_view user, string_view password) const;
    Account* get(Id id);
    const Account* get(Id id) const;
    const Account& require(Id id) const;
    const Account* named(string_view username) const;
    const AccountEntry* all(size_t& count) const {
        count = accountCount;
        return accountEntries;
    }
    void edit(Id id, string_view display, string_view bio, string_view avatar, bool privacy);
    void follow(Id from, Id target);
    void answer(Id owner, Id requester, bool accept);
    void toggle(Id from, Id target, Relation kind);
    bool has(Id from, Id target, Relation kind) const;
    bool blocked(Id a, Id b) const;
    bool visible(Id viewer, Id subject, bool content) const;
    bool commentVisible(Id viewer, Id author, Id owner) const;
    Id* connected(Id owner, bool followers, size_t& count) const;
    Id* requests(Id owner, size_t& count) const;
    void erase(Id id);
    void loadAccounts(const FileManager& files);
    void loadRelations(const FileManager& files);
    void loadIndex(const FileManager& files);
    void save(const FileManager& files) const;

private:
    void dropFollows(Id a, Id b);
    void clearEntries();

    EventBus& events_;
    Id& next_;

    AccountEntry* accountEntries = nullptr;
    size_t accountCount = 0;

    UsernameIndexEntry* indexEntries = nullptr;
    size_t indexCount = 0;

    Relationship* relationEntries = nullptr;
    size_t relationCount = 0;
};