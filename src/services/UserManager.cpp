#include "UserManager.h"
#include "FileManager.h"
#include "core/Error.h"
#include "core/RollNumber.h"
#include "models/AccountFactory.h"
#include <algorithm>
#include <sstream>
#include <set>
#include <tuple>

namespace ftg {
Id UserManager::create(AccountType type, std::string_view user, std::string_view display, std::string_view password, std::string_view roll) {
    auto account = AccountFactory::make(type);
    account->initialize(next_, user, display, password, roll);
    if (named(account->username())) throw RuleError("That username is already in use.");
    for (const auto& entry : accounts_) {
        if (!account->roll().empty() && entry.second->roll() == account->roll()) throw RuleError("That roll number already has an account.");
    }
    if (next_ == UINT32_MAX) throw RuleError("No account IDs remain.");
    const Id id = next_++;
    index_.emplace(account->username(), id);
    accounts_.emplace(id, std::move(account));
    events_.publish({EventKind::Activity, id, 0, 0, 0, "account.created"});
    return id;
}
const Account* UserManager::get(Id id) const {
    const auto found = accounts_.find(id);
    return found == accounts_.end() ? nullptr : found->second.get();
}
Account* UserManager::get(Id id) { return const_cast<Account*>(static_cast<const UserManager&>(*this).get(id)); }
const Account& UserManager::require(Id id) const {
    const auto* account = get(id);
    if (!account) throw RuleError("This account is unavailable.");
    return *account;
}
const Account* UserManager::named(std::string_view username) const {
    const auto found = index_.find(lower(username));
    return found == index_.end() ? nullptr : get(found->second);
}
Id UserManager::login(std::string_view user, std::string_view password) const {
    const auto* account = named(user);
    if (!account || !account->authenticates(password)) throw RuleError("Username or password is incorrect.");
    events_.publish({EventKind::Activity, account->id(), 0, 0, 0, "account.login"});
    return account->id();
}
void UserManager::edit(Id id, std::string_view display, std::string_view bio, std::string_view avatar, bool privacy) {
    require(id);
    auto& account = *get(id);
    account.edit(display, bio, avatar);
    account.setPrivate(privacy);
    events_.publish({EventKind::Activity, id, 0, 0, 0, "account.edited"});
}
bool UserManager::has(Id from, Id target, Relation kind) const {
    return std::any_of(relations_.begin(), relations_.end(), [=](const auto& r) {
        return r.from() == from && r.to() == target && r.kind() == kind;
    });
}
bool UserManager::blocked(Id a, Id b) const { return has(a, b, Relation::Block) || has(b, a, Relation::Block); }
bool UserManager::visible(Id viewer, Id subject, bool content) const {
    const auto* account = get(subject);
    return account && !blocked(viewer, subject) &&
        (!content || account->canShowContent(viewer == subject, has(viewer, subject, Relation::Follow)));
}
bool UserManager::commentVisible(Id viewer, Id author, Id owner) const {
    return visible(viewer, author, false) && (viewer == author || viewer == owner || !has(owner, author, Relation::Restrict));
}
void UserManager::follow(Id from, Id target) {
    require(from);
    const auto& account = require(target);
    if (from == target || blocked(from, target)) throw RuleError("This account cannot be followed.");
    auto existing = std::find_if(relations_.begin(), relations_.end(), [=](const auto& r) {
        return r.from() == from && r.to() == target && (r.kind() == Relation::Follow || r.kind() == Relation::Pending);
    });
    if (existing != relations_.end()) {
        relations_.erase(existing);
        events_.publish({EventKind::Activity, from, target, 0, 0, "follow.removed"});
        return;
    }
    const bool pending = account.isPrivate();
    relations_.emplace_back(from, target, pending ? Relation::Pending : Relation::Follow);
    events_.publish({pending ? EventKind::Request : EventKind::Follow, from, target, 0, 0, pending ? "follow.requested" : "follow.added"});
}
void UserManager::answer(Id owner, Id requester, bool accept) {
    require(owner); require(requester);
    auto pending = std::find_if(relations_.begin(), relations_.end(), [=](const auto& r) {
        return r.from() == requester && r.to() == owner && r.kind() == Relation::Pending;
    });
    if (pending == relations_.end() || blocked(owner, requester)) throw RuleError("That request is no longer pending.");
    if (accept) pending->setKind(Relation::Follow);
    else relations_.erase(pending);
    events_.publish({accept ? EventKind::Accepted : EventKind::Activity, owner, requester, 0, 0, accept ? "follow.accepted" : "follow.declined"});
}
void UserManager::dropFollows(Id a, Id b) {
    relations_.erase(std::remove_if(relations_.begin(), relations_.end(), [=](const auto& r) {
        return ((r.from() == a && r.to() == b) || (r.from() == b && r.to() == a)) &&
            (r.kind() == Relation::Follow || r.kind() == Relation::Pending);
    }), relations_.end());
}
void UserManager::toggle(Id from, Id target, Relation kind) {
    require(from); require(target);
    if (from == target || kind == Relation::Follow || kind == Relation::Pending) throw RuleError("Invalid relationship action.");
    auto existing = std::find_if(relations_.begin(), relations_.end(), [=](const auto& r) {
        return r.from() == from && r.to() == target && r.kind() == kind;
    });
    if (existing != relations_.end()) relations_.erase(existing);
    else {
        relations_.emplace_back(from, target, kind);
        if (kind == Relation::Block) dropFollows(from, target);
    }
    events_.publish({EventKind::Activity, from, target, 0, 0, "relationship.changed"});
}
std::vector<Id> UserManager::connected(Id owner, bool followers) const {
    std::vector<Id> results;
    for (const auto& r : relations_) {
        if (r.kind() != Relation::Follow) continue;
        if (followers && r.to() == owner) results.push_back(r.from());
        if (!followers && r.from() == owner) results.push_back(r.to());
    }
    return results;
}
std::vector<Id> UserManager::requests(Id owner) const {
    std::vector<Id> results;
    for (const auto& r : relations_) if (r.kind() == Relation::Pending && r.to() == owner) results.push_back(r.from());
    return results;
}
void UserManager::erase(Id id) {
    index_.erase(require(id).username());
    accounts_.erase(id);
    relations_.erase(std::remove_if(relations_.begin(), relations_.end(), [=](const auto& r) {
        return r.from() == id || r.to() == id;
    }), relations_.end());
    events_.publish({EventKind::Activity, id, 0, 0, 0, "account.deleted"});
}

void UserManager::loadAccounts(const FileManager& files) {
    decltype(accounts_) accounts;
    decltype(index_) index;
    std::map<std::string, Id> rolls;
    auto next = next_;
    files.readRecords("users.dat", [&](std::uint8_t tag, Reader& in) {
        auto account = AccountFactory::make(static_cast<AccountType>(tag));
        account->read(in);
        const auto id = account->id();
        if (id == UINT32_MAX || !index.emplace(account->username(), id).second ||
            (!account->roll().empty() && !rolls.emplace(account->roll(), id).second) ||
            !accounts.emplace(id, std::move(account)).second) throw DataError("Duplicate or invalid account identity");
        next = std::max(next, id + 1);
    });
    accounts_ = std::move(accounts);
    index_ = std::move(index);
    next_ = next;
}
void UserManager::loadRelations(const FileManager& files) {
    decltype(relations_) relations;
    std::set<std::tuple<Id, Id, std::uint8_t>> unique;
    files.readRecords("follows.dat", [&](std::uint8_t tag, Reader& in) {
        if (tag < 1 || tag > 5) throw DataError("Unknown relation type");
        Relationship relation;
        relation.setKind(static_cast<Relation>(tag));
        relation.read(in);
        if (get(relation.from()) && get(relation.to())) {
            const auto type = tag == 2 ? std::uint8_t{1} : tag;
            if (!unique.emplace(relation.from(), relation.to(), type).second) throw DataError("Duplicate relationship");
            relations.push_back(relation);
        }
    });
    relations_ = std::move(relations);
}
void UserManager::loadIndex(const FileManager& files) {
    if (!files.exists("users_index.txt")) return;
    std::istringstream input(files.readText("users_index.txt"));
    decltype(index_) index;
    std::string line;
    while (std::getline(input, line)) {
        std::istringstream row(line);
        std::string username, roll, extra;
        Id id = 0;
        if (!(row >> username >> roll >> id) || row >> extra || !get(id) ||
            require(id).username() != username || (require(id).roll().empty() ? "-" : require(id).roll()) != roll ||
            !index.emplace(username, id).second) throw DataError("Invalid users_index.txt");
    }
    if (index.size() != accounts_.size()) throw DataError("Incomplete users_index.txt");
    index_ = std::move(index);
}
void UserManager::save(const FileManager& files) const {
    std::vector<const Serializable*> records;
    std::ostringstream index;
    for (const auto& entry : accounts_) {
        const auto& a = *entry.second;
        records.push_back(&a);
        index << a.username() << '\t' << (a.roll().empty() ? "-" : a.roll()) << '\t' << a.id() << '\n';
    }
    files.writeRecords("users.dat", records);
    files.text("users_index.txt", index.str());
    records.clear();
    for (const auto& relation : relations_) records.push_back(&relation);
    files.writeRecords("follows.dat", records);
}
}
