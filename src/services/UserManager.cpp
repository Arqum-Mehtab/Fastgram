#include "UserManager.h"
#include "FileManager.h"
#include "core/Error.h"
#include "core/Reader.h"
#include "core/RollNumber.h"
#include "core/Writer.h"
#include "models/AccountFactory.h"
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>

using namespace std;

    Account* cloneAccount(const Account* source) {
        if (!source) {
            return nullptr;
        }
        Writer buffer;
        source->write(buffer);
        Reader input(buffer.bytes());
        Account* copy = AccountFactory::make(source->type()).release();
         copy->read(input);
            delete copy;
            throw;
        return copy;
    }

    void appendAccountEntry(AccountEntry*& entries, size_t& count, Id id, Account* account) {
        AccountEntry* grown = new AccountEntry[count + 1];
        for (size_t i = 0; i < count; ++i) {
            grown[i] = entries[i];
        }
        grown[count].accountId = id;
        grown[count].account = account;
        delete[] entries;
        entries = grown;
        ++count;
    }

    void removeAccountAt(AccountEntry*& entries, size_t& count, size_t index) {
        delete entries[index].account;
        if (count <= 1) {
            delete[] entries;
            entries = nullptr;
            count = 0;
            return;
        }
        AccountEntry* shrunk = new AccountEntry[count - 1];
        for (size_t i = 0, out = 0; i < count; ++i) {
            if (i != index) {
                shrunk[out++] = entries[i];
            }
        }
        delete[] entries;
        entries = shrunk;
        --count;
    }

    void appendIndexEntry(UsernameIndexEntry*& entries, size_t& count, const string& username, Id id) {
        UsernameIndexEntry* grown = new UsernameIndexEntry[count + 1];
        for (size_t i = 0; i < count; ++i) {
            grown[i] = entries[i];
        }
        grown[count].username = username;
        grown[count].accountId = id;
        delete[] entries;
        entries = grown;
        ++count;
    }

    void removeIndexAt(UsernameIndexEntry*& entries, size_t& count, size_t index) {
        if (count <= 1) {
            delete[] entries;
            entries = nullptr;
            count = 0;
            return;
        }
        UsernameIndexEntry* shrunk = new UsernameIndexEntry[count - 1];
        for (size_t i = 0, out = 0; i < count; ++i) {
            if (i != index) {
                shrunk[out++] = entries[i];
            }
        }
        delete[] entries;
        entries = shrunk;
        --count;
    }

    void appendRelationEntry(Relationship*& entries, size_t& count, const Relationship& relation) {
        Relationship* grown = new Relationship[count + 1];
        for (size_t i = 0; i < count; ++i) {
            grown[i] = entries[i];
        }
        grown[count] = relation;
        delete[] entries;
        entries = grown;
        ++count;
    }

    void removeRelationAt(Relationship*& entries, size_t& count, size_t index) {
        if (count <= 1) {
            delete[] entries;
            entries = nullptr;
            count = 0;
            return;
        }
        Relationship* shrunk = new Relationship[count - 1];
        for (size_t i = 0, out = 0; i < count; ++i) {
            if (i != index) {
                shrunk[out++] = entries[i];
            }
        }
        delete[] entries;
        entries = shrunk;
        --count;
    }

    bool isWhitespace(char ch) {
        return ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n' || ch == '\v' || ch == '\f';
    }

    string nextToken(const string& line, size_t& cursor) {
        while (cursor < line.size() && isWhitespace(line[cursor])) {
            ++cursor;
        }
        const size_t start = cursor;
        while (cursor < line.size() && !isWhitespace(line[cursor])) {
            ++cursor;
        }
        return line.substr(start, cursor - start);
    }

    bool parseIdToken(const string& text, Id& outId) {
        if (text.empty() || text.find_first_not_of("0123456789") != string::npos) {
            return false;
        }
        unsigned long long parsed = 0;
        try {
            parsed = stoull(text);
        }
        catch (...) {
            return false;
        }
        if (parsed > UINT32_MAX) {
            return false;
        }
        outId = static_cast<Id>(parsed);
        return true;
    }

UserManager::~UserManager() {
    clearEntries();
}

UserManager::UserManager(const UserManager& otherManager)
    : events_(otherManager.events_),
    next_(otherManager.next_) {
    if (otherManager.accountCount > 0) {
        accountEntries = new AccountEntry[otherManager.accountCount];
        accountCount = otherManager.accountCount;
        for (size_t i = 0; i < accountCount; ++i) {
            accountEntries[i].accountId = otherManager.accountEntries[i].accountId;
            accountEntries[i].account = cloneAccount(otherManager.accountEntries[i].account);
        }
    }
    if (otherManager.indexCount > 0) {
        indexEntries = new UsernameIndexEntry[otherManager.indexCount];
        indexCount = otherManager.indexCount;
        for (size_t i = 0; i < indexCount; ++i) {
            indexEntries[i] = otherManager.indexEntries[i];
        }
    }
    if (otherManager.relationCount > 0) {
        relationEntries = new Relationship[otherManager.relationCount];
        relationCount = otherManager.relationCount;
        for (size_t i = 0; i < relationCount; ++i) {
            relationEntries[i] = otherManager.relationEntries[i];
        }
    }
}

UserManager& UserManager::operator=(const UserManager& otherManager) {
    if (this == &otherManager) {
        return *this;
    }

    UserManager copy(otherManager);
    clearEntries();

    accountEntries = copy.accountEntries;
    accountCount = copy.accountCount;
    copy.accountEntries = nullptr;
    copy.accountCount = 0;

    indexEntries = copy.indexEntries;
    indexCount = copy.indexCount;
    copy.indexEntries = nullptr;
    copy.indexCount = 0;

    relationEntries = copy.relationEntries;
    relationCount = copy.relationCount;
    copy.relationEntries = nullptr;
    copy.relationCount = 0;

    return *this;
}

void UserManager::clearEntries() {
    for (size_t i = 0; i < accountCount; ++i) {
        delete accountEntries[i].account;
    }
    delete[] accountEntries;
    accountEntries = nullptr;
    accountCount = 0;

    delete[] indexEntries;
    indexEntries = nullptr;
    indexCount = 0;

    delete[] relationEntries;
    relationEntries = nullptr;
    relationCount = 0;
}

Id UserManager::create(AccountType type, string_view user, string_view display, string_view password, string_view roll) {
    Account* account = AccountFactory::make(type).release();
    try {
        account->initialize(next_, string(user), string(display), string(password), string(roll));
        if (named(account->username())) {
            throw RuleError("That username is already in use.");
        }
        for (size_t i = 0; i < accountCount; ++i) {
            if (!account->roll().empty() && accountEntries[i].account->roll() == account->roll()) {
                throw RuleError("That roll number already has an account.");
            }
        }
        if (next_ == UINT32_MAX) {
            throw RuleError("No account IDs remain.");
        }
    }
    catch (...) {
        delete account;
        throw;
    }

    const Id id = next_++;
    appendIndexEntry(indexEntries, indexCount, account->username(), id);
    appendAccountEntry(accountEntries, accountCount, id, account);
    events_.publish({ EventKind::Activity, id, 0, 0, 0, "account.created" });
    return id;
}

const Account* UserManager::get(Id id) const {
    for (size_t i = 0; i < accountCount; ++i) {
        if (accountEntries[i].accountId == id) {
            return accountEntries[i].account;
        }
    }
    return nullptr;
}

Account* UserManager::get(Id id) {
    return const_cast<Account*>(static_cast<const UserManager&>(*this).get(id));
}

const Account& UserManager::require(Id id) const {
    const Account* account = get(id);
    if (!account) {
        throw RuleError("This account is unavailable.");
    }
    return *account;
}

const Account* UserManager::named(string_view username) const {
    const string normalized = lower(username);
    for (size_t i = 0; i < indexCount; ++i) {
        if (indexEntries[i].username == normalized) {
            return get(indexEntries[i].accountId);
        }
    }
    return nullptr;
}

Id UserManager::login(string_view user, string_view password) const {
    const Account* account = named(user);
    if (!account || !account->authenticates(string(password))) {
        throw RuleError("Username or password is incorrect.");
    }
    events_.publish({ EventKind::Activity, account->id(), 0, 0, 0, "account.login" });
    return account->id();
}

void UserManager::edit(Id id, string_view display, string_view bio, string_view avatar, bool privacy) {
    require(id);
    Account& account = *get(id);
    account.edit(string(display), string(bio), string(avatar));
    account.setPrivate(privacy);
    events_.publish({ EventKind::Activity, id, 0, 0, 0, "account.edited" });
}

bool UserManager::has(Id from, Id target, Relation kind) const {
    for (size_t i = 0; i < relationCount; ++i) {
        const Relationship& r = relationEntries[i];
        if (r.from() == from && r.to() == target && r.kind() == kind) {
            return true;
        }
    }
    return false;
}

bool UserManager::blocked(Id a, Id b) const {
    return has(a, b, Relation::Block) || has(b, a, Relation::Block);
}

bool UserManager::visible(Id viewer, Id subject, bool content) const {
    const Account* account = get(subject);
    return account && !blocked(viewer, subject) &&
        (!content || account->canShowContent(viewer == subject, has(viewer, subject, Relation::Follow)));
}

bool UserManager::commentVisible(Id viewer, Id author, Id owner) const {
    return visible(viewer, author, false) && (viewer == author || viewer == owner || !has(owner, author, Relation::Restrict));
}

void UserManager::follow(Id from, Id target) {
    require(from);
    const Account& account = require(target);
    if (from == target || blocked(from, target)) {
        throw RuleError("This account cannot be followed.");
    }
    for (size_t i = 0; i < relationCount; ++i) {
        const Relationship& r = relationEntries[i];
        if (r.from() == from && r.to() == target && (r.kind() == Relation::Follow || r.kind() == Relation::Pending)) {
            removeRelationAt(relationEntries, relationCount, i);
            events_.publish({ EventKind::Activity, from, target, 0, 0, "follow.removed" });
            return;
        }
    }
    const bool pending = account.isPrivate();
    appendRelationEntry(relationEntries, relationCount, Relationship(from, target, pending ? Relation::Pending : Relation::Follow));
    events_.publish({ pending ? EventKind::Request : EventKind::Follow, from, target, 0, 0, pending ? "follow.requested" : "follow.added" });
}

void UserManager::answer(Id owner, Id requester, bool accept) {
    require(owner);
    require(requester);
    size_t foundIndex = relationCount;
    for (size_t i = 0; i < relationCount; ++i) {
        const Relationship& r = relationEntries[i];
        if (r.from() == requester && r.to() == owner && r.kind() == Relation::Pending) {
            foundIndex = i;
            break;
        }
    }
    if (foundIndex == relationCount || blocked(owner, requester)) {
        throw RuleError("That request is no longer pending.");
    }
    if (accept) {
        relationEntries[foundIndex].setKind(Relation::Follow);
    }
    else {
        removeRelationAt(relationEntries, relationCount, foundIndex);
    }
    events_.publish({ accept ? EventKind::Accepted : EventKind::Activity, owner, requester, 0, 0, accept ? "follow.accepted" : "follow.declined" });
}

void UserManager::dropFollows(Id a, Id b) {
    if (relationCount == 0) {
        return;
    }
    size_t kept = 0;
    for (size_t i = 0; i < relationCount; ++i) {
        const Relationship& r = relationEntries[i];
        const bool isFollowBetween = ((r.from() == a && r.to() == b) || (r.from() == b && r.to() == a)) &&
            (r.kind() == Relation::Follow || r.kind() == Relation::Pending);
        if (!isFollowBetween) {
            ++kept;
        }
    }
    if (kept == relationCount) {
        return;
    }
    if (kept == 0) {
        delete[] relationEntries;
        relationEntries = nullptr;
        relationCount = 0;
        return;
    }
    Relationship* shrunk = new Relationship[kept];
    for (size_t i = 0, out = 0; i < relationCount; ++i) {
        const Relationship& r = relationEntries[i];
        const bool isFollowBetween = ((r.from() == a && r.to() == b) || (r.from() == b && r.to() == a)) &&
            (r.kind() == Relation::Follow || r.kind() == Relation::Pending);
        if (!isFollowBetween) {
            shrunk[out++] = r;
        }
    }
    delete[] relationEntries;
    relationEntries = shrunk;
    relationCount = kept;
}

void UserManager::toggle(Id from, Id target, Relation kind) {
    require(from);
    require(target);
    if (from == target || kind == Relation::Follow || kind == Relation::Pending) {
        throw RuleError("Invalid relationship action.");
    }
    size_t foundIndex = relationCount;
    for (size_t i = 0; i < relationCount; ++i) {
        const Relationship& r = relationEntries[i];
        if (r.from() == from && r.to() == target && r.kind() == kind) {
            foundIndex = i;
            break;
        }
    }
    if (foundIndex < relationCount) {
        removeRelationAt(relationEntries, relationCount, foundIndex);
    }
    else {
        appendRelationEntry(relationEntries, relationCount, Relationship(from, target, kind));
        if (kind == Relation::Block) {
            dropFollows(from, target);
        }
    }
    events_.publish({ EventKind::Activity, from, target, 0, 0, "relationship.changed" });
}

Id* UserManager::connected(Id owner, bool followers, size_t& count) const {
    count = 0;
    for (size_t i = 0; i < relationCount; ++i) {
        const Relationship& r = relationEntries[i];
        if (r.kind() != Relation::Follow) continue;
        if ((followers && r.to() == owner) || (!followers && r.from() == owner)) {
            ++count;
        }
    }
    if (count == 0) {
        return nullptr;
    }
    Id* results = new Id[count];
    size_t out = 0;
    for (size_t i = 0; i < relationCount; ++i) {
        const Relationship& r = relationEntries[i];
        if (r.kind() != Relation::Follow) continue;
        if (followers && r.to() == owner) {
            results[out++] = r.from();
        }
        else if (!followers && r.from() == owner) {
            results[out++] = r.to();
        }
    }
    return results;
}

Id* UserManager::requests(Id owner, size_t& count) const {
    count = 0;
    for (size_t i = 0; i < relationCount; ++i) {
        const Relationship& r = relationEntries[i];
        if (r.kind() == Relation::Pending && r.to() == owner) {
            ++count;
        }
    }
    if (count == 0) {
        return nullptr;
    }
    Id* results = new Id[count];
    size_t out = 0;
    for (size_t i = 0; i < relationCount; ++i) {
        const Relationship& r = relationEntries[i];
        if (r.kind() == Relation::Pending && r.to() == owner) {
            results[out++] = r.from();
        }
    }
    return results;
}

void UserManager::erase(Id id) {
    const string username = require(id).username();

    for (size_t i = 0; i < indexCount; ++i) {
        if (indexEntries[i].username == username) {
            removeIndexAt(indexEntries, indexCount, i);
            break;
        }
    }

    for (size_t i = 0; i < accountCount; ++i) {
        if (accountEntries[i].accountId == id) {
            removeAccountAt(accountEntries, accountCount, i);
            break;
        }
    }

    if (relationCount > 0) {
        size_t kept = 0;
        for (size_t i = 0; i < relationCount; ++i) {
            if (relationEntries[i].from() != id && relationEntries[i].to() != id) {
                ++kept;
            }
        }
        if (kept == 0) {
            delete[] relationEntries;
            relationEntries = nullptr;
            relationCount = 0;
        }
        else if (kept < relationCount) {
            Relationship* shrunk = new Relationship[kept];
            for (size_t i = 0, out = 0; i < relationCount; ++i) {
                if (relationEntries[i].from() != id && relationEntries[i].to() != id) {
                    shrunk[out++] = relationEntries[i];
                }
            }
            delete[] relationEntries;
            relationEntries = shrunk;
            relationCount = kept;
        }
    }

    events_.publish({ EventKind::Activity, id, 0, 0, 0, "account.deleted" });
}

void UserManager::loadAccounts(const FileManager& files) {
    AccountEntry* loadedAccounts = nullptr;
    size_t loadedAccountCount = 0;
    UsernameIndexEntry* loadedIndex = nullptr;
    size_t loadedIndexCount = 0;
    Id next = next_;

    try {
        files.readRecords("users.dat", [&](uint8_t tag, Reader& in) {
            Account* account = AccountFactory::make(static_cast<AccountType>(tag)).release();
            try {
                account->read(in);
                const Id id = account->id();
                if (id == UINT32_MAX) {
                    throw DataError("Duplicate or invalid account identity");
                }
                for (size_t i = 0; i < loadedAccountCount; ++i) {
                    if (loadedAccounts[i].accountId == id ||
                        loadedAccounts[i].account->username() == account->username() ||
                        (!account->roll().empty() && loadedAccounts[i].account->roll() == account->roll())) {
                        throw DataError("Duplicate or invalid account identity");
                    }
                }
                if (id + 1 > next) {
                    next = id + 1;
                }
                appendIndexEntry(loadedIndex, loadedIndexCount, account->username(), id);
                appendAccountEntry(loadedAccounts, loadedAccountCount, id, account);
            }
            catch (...) {
                delete account;
                throw;
            }
            });
    }
    catch (...) {
        for (size_t i = 0; i < loadedAccountCount; ++i) {
            delete loadedAccounts[i].account;
        }
        delete[] loadedAccounts;
        delete[] loadedIndex;
        throw;
    }

    for (size_t i = 0; i < accountCount; ++i) {
        delete accountEntries[i].account;
    }
    delete[] accountEntries;
    accountEntries = loadedAccounts;
    accountCount = loadedAccountCount;

    delete[] indexEntries;
    indexEntries = loadedIndex;
    indexCount = loadedIndexCount;

    next_ = next;
}

void UserManager::loadRelations(const FileManager& files) {
    Relationship* loadedRelations = nullptr;
    size_t loadedRelationCount = 0;

    try {
        files.readRecords("follows.dat", [&](uint8_t tag, Reader& in) {
            if (tag < 1 || tag > 5) {
                throw DataError("Unknown relation type");
            }
            Relationship relation;
            relation.setKind(static_cast<Relation>(tag));
            relation.read(in);
            if (get(relation.from()) && get(relation.to())) {
                const uint8_t type = tag == 2 ? uint8_t{ 1 } : tag;
                for (size_t i = 0; i < loadedRelationCount; ++i) {
                    const Relationship& existing = loadedRelations[i];
                    uint8_t existingType = static_cast<uint8_t>(existing.kind());
                    if (existingType == 2) {
                        existingType = 1;
                    }
                    if (existing.from() == relation.from() && existing.to() == relation.to() && existingType == type) {
                        throw DataError("Duplicate relationship");
                    }
                }
                appendRelationEntry(loadedRelations, loadedRelationCount, relation);
            }
            });
    }
    catch (...) {
        delete[] loadedRelations;
        throw;
    }

    delete[] relationEntries;
    relationEntries = loadedRelations;
    relationCount = loadedRelationCount;
}

void UserManager::loadIndex(const FileManager& files) {
    if (!files.exists("users_index.txt")) {
        return;
    }

    const string content = files.readText("users_index.txt");
    UsernameIndexEntry* loadedIndex = nullptr;
    size_t loadedIndexCount = 0;

    try {
        size_t pos = 0;
        while (pos < content.size()) {
            const size_t end = content.find('\n', pos);
            string line = end == string::npos ? content.substr(pos) : content.substr(pos, end - pos);
            pos = end == string::npos ? content.size() : end + 1;

            if (!line.empty() && line.back() == '\r') {
                line.pop_back();
            }

            size_t cursor = 0;
            const string username = nextToken(line, cursor);
            const string roll = nextToken(line, cursor);
            const string idToken = nextToken(line, cursor);
            while (cursor < line.size() && isWhitespace(line[cursor])) {
                ++cursor;
            }

            Id id = 0;
            if (username.empty() || roll.empty() || idToken.empty() || cursor != line.size() ||
                !parseIdToken(idToken, id) || !get(id) ||
                require(id).username() != username ||
                (require(id).roll().empty() ? "-" : require(id).roll()) != roll) {
                throw DataError("Invalid users_index.txt");
            }

            for (size_t i = 0; i < loadedIndexCount; ++i) {
                if (loadedIndex[i].username == username) {
                    throw DataError("Invalid users_index.txt");
                }
            }
            appendIndexEntry(loadedIndex, loadedIndexCount, username, id);
        }

        if (loadedIndexCount != accountCount) {
            throw DataError("Incomplete users_index.txt");
        }
    }
    catch (...) {
        delete[] loadedIndex;
        throw;
    }

    delete[] indexEntries;
    indexEntries = loadedIndex;
    indexCount = loadedIndexCount;
}

void UserManager::save(const FileManager& files) const {
    const Serializable** accountRecords = accountCount > 0 ? new const Serializable * [accountCount] : nullptr;
    string indexOutput;
    for (size_t i = 0; i < accountCount; ++i) {
        const Account& a = *accountEntries[i].account;
        accountRecords[i] = &a;
        indexOutput += a.username();
        indexOutput += '\t';
        indexOutput += a.roll().empty() ? "-" : a.roll();
        indexOutput += '\t';
        indexOutput += to_string(a.id());
        indexOutput += '\n';
    }
    try {
        files.writeRecords("users.dat", accountRecords, accountCount);
    }
    catch (...) {
        delete[] accountRecords;
        throw;
    }
    delete[] accountRecords;

    files.text("users_index.txt", indexOutput);

    const Serializable** relationRecords = relationCount > 0 ? new const Serializable * [relationCount] : nullptr;
    for (size_t i = 0; i < relationCount; ++i) {
        relationRecords[i] = &relationEntries[i];
    }
    try {
        files.writeRecords("follows.dat", relationRecords, relationCount);
    }
    catch (...) {
        delete[] relationRecords;
        throw;
    }
    delete[] relationRecords;
}