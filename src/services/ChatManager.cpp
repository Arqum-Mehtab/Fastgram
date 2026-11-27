#include "ChatManager.h"
#include "FileManager.h"
#include "core/Error.h"
#include "core/RollNumber.h"
#include "models/ImageMessage.h"
#include "models/TextMessage.h"
#include <algorithm>
#include <set>

namespace ftg {
namespace {
std::unique_ptr<Message> makeMessage(MessageKind kind) {
    switch (kind) {
    case MessageKind::Text: return std::make_unique<TextMessage>();
    case MessageKind::Image: return std::make_unique<ImageMessage>();
    }
    throw DataError("Unknown message type tag");
}
}
ChatManager::ChatManager(const UserManager& users, EventBus& events, Id& next)
    : users_(users), events_(events), next_(next) {}
std::pair<Id, Id> ChatManager::key(Id a, Id b) { return {std::min(a, b), std::max(a, b)}; }
Id ChatManager::send(Id from, Id to, MessageKind kind, std::string_view value, double now) {
    if (!users_.require(from).allowsPasswordLogin()) throw RuleError("Only the practice service sends bot messages.");
    return insert(from, to, kind, value, now);
}
Id ChatManager::insert(Id from, Id to, MessageKind kind, std::string_view value, double now, Id reply) {
    if (!users_.visible(from, to, false) || !users_.visible(to, from, false)) throw RuleError("This conversation is unavailable.");
    if (next_ == UINT32_MAX) throw RuleError("No message IDs remain.");
    auto item = makeMessage(kind);
    item->initialize(next_, from, to, reply, value);
    const Id id = next_++;
    auto* stored = item.get();
    chats_[key(from, to)].add(std::move(item));
    messages_.emplace(id, stored);
    delivery_.emplace(id, now + .45);
    const bool toBot = !users_.require(to).allowsPasswordLogin();
    if (toBot) bot_.emplace(id, now + 1.6);
    events_.publish({toBot ? EventKind::Activity : EventKind::Message, from, to, 0, id, "message.sent"});
    return id;
}
bool ChatManager::advance(double now) {
    bool changed = false;
    for (auto it = delivery_.begin(); it != delivery_.end();) {
        if (now < it->second) { ++it; continue; }
        changed = messages_.at(it->first)->deliver() || changed;
        it = delivery_.erase(it);
    }
    for (auto it = bot_.begin(); it != bot_.end();) {
        if (now < it->second) { ++it; continue; }
        const auto* request = messages_.at(it->first);
        it = bot_.erase(it);
        if (!users_.visible(request->sender(), request->recipient(), false)) continue;
        const auto answer = users_.require(request->recipient()).response(lower(request->summary()));
        if (answer.empty()) continue;
        request = messages_.at(request->id());
        messages_.at(request->id())->see();
        insert(request->recipient(), request->sender(), MessageKind::Text, answer, now, request->id());
        changed = true;
    }
    return changed;
}
bool ChatManager::seen(Id viewer, Id peer) {
    if (!users_.visible(viewer, peer, false)) return false;
    const auto found = chats_.find(key(viewer, peer));
    return found != chats_.end() && found->second.markSeen(viewer);
}
const Conversation* ChatManager::conversation(Id viewer, Id peer) const {
    if (!users_.visible(viewer, peer, false)) return nullptr;
    const auto found = chats_.find(key(viewer, peer));
    return found == chats_.end() ? nullptr : &found->second;
}
std::vector<std::pair<Id, const Conversation*>> ChatManager::inbox(Id viewer) const {
    std::vector<std::pair<Id, const Conversation*>> list;
    for (const auto& item : chats_) {
        const auto [a, b] = item.first;
        if (a != viewer && b != viewer) continue;
        const auto peer = a == viewer ? b : a;
        if (users_.visible(viewer, peer, false)) list.emplace_back(peer, &item.second);
    }
    std::sort(list.begin(), list.end(), [](const auto& a, const auto& b) {
        return a.second->latest().id() > b.second->latest().id();
    });
    return list;
}
void ChatManager::removeAccount(Id person) {
    for (auto it = chats_.begin(); it != chats_.end();) {
        if (it->first.first != person && it->first.second != person) { ++it; continue; }
        for (const auto& message : it->second.messages()) {
            messages_.erase(message->id());
            delivery_.erase(message->id());
            bot_.erase(message->id());
        }
        it = chats_.erase(it);
    }
}
void ChatManager::load(const FileManager& files) {
    std::map<Id, std::unique_ptr<Message>> loaded;
    auto next = next_;
    files.readRecords("messages.dat", [&](std::uint8_t tag, Reader& in) {
        auto item = makeMessage(static_cast<MessageKind>(tag));
        item->read(in);
        const auto id = item->id();
        if (id == UINT32_MAX) throw DataError("Invalid message ID");
        next = std::max(next, id + 1);
        if (users_.get(item->sender()) && users_.get(item->recipient()) &&
            !loaded.emplace(id, std::move(item)).second) throw DataError("Duplicate message ID");
    });
    std::set<Id> answered;
    for (const auto& entry : loaded) if (entry.second->replyTo()) answered.insert(entry.second->replyTo());
    chats_.clear(); messages_.clear(); delivery_.clear(); bot_.clear();
    for (auto& entry : loaded) {
        auto& item = entry.second;
        const auto id = item->id();
        if (item->delivery() == Delivery::Sent) delivery_.emplace(id, .45);
        if (!users_.require(item->recipient()).allowsPasswordLogin() && !answered.count(id)) bot_.emplace(id, 1.6);
        messages_.emplace(id, item.get());
        chats_[key(item->sender(), item->recipient())].add(std::move(item));
    }
    next_ = next;
}
void ChatManager::save(const FileManager& files) const {
    std::vector<const Serializable*> records;
    for (const auto& item : messages_) records.push_back(item.second);
    files.writeRecords("messages.dat", records);
}
}
