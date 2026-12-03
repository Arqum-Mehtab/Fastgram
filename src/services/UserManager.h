#pragma once
#include "core/DynamicArray.h"
#include "core/EventBus.h"
#include "models/Account.h"
#include "models/Relationship.h"
#include <string>

class FileManager;

struct UsernameIndexEntry
{
    std::string username="";
    Id id=0;
};

class UserManager
{
public:
    UserManager(EventBus& events, Id& next) : events_(events), next_(next) {}
    ~UserManager();
    UserManager(const UserManager&)=delete;
    UserManager& operator=(const UserManager&)=delete;
    Id create(AccountType type, const std::string& user, const std::string& display, const std::string& password, const std::string& roll="");
    Id login(const std::string& user, const std::string& password) const;
    Account* get(Id id);
    const Account* get(Id id) const;
    const Account& require(Id id) const;
    const Account* named(const std::string& username) const;
    const DynamicArray<Account*>& all() const
    {
        return accounts_;
    }
    void edit(Id id, const std::string& display, const std::string& bio, const std::string& avatar, bool privacy);
    void follow(Id from, Id target);
    void answer(Id owner, Id requester, bool accept);
    void toggle(Id from, Id target, Relation kind);
    bool has(Id from, Id target, Relation kind) const;
    bool blocked(Id a, Id b) const;
    bool visible(Id viewer, Id subject, bool content) const;
    bool commentVisible(Id viewer, Id author, Id owner) const;
    DynamicArray<Id> connected(Id owner, bool followers) const;
    DynamicArray<Id> requests(Id owner) const;
    void erase(Id id);
    void loadAccounts(const FileManager& files);
    void loadRelations(const FileManager& files);
    void loadIndex(const FileManager& files);
    void save(const FileManager& files) const;
private:
    void dropFollows(Id a, Id b);
    int findAccountIndex(Id id) const;
    int findIndexEntry(const std::string& username) const;
    EventBus& events_;
    Id& next_;
    DynamicArray<Account*> accounts_;
    DynamicArray<UsernameIndexEntry> index_;
    DynamicArray<Relationship> relations_;
};
