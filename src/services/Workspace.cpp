#include "Workspace.h"
#include "core/Error.h"
#include <sstream>
#include <utility>

namespace ftg {
Workspace::Workspace(std::filesystem::path data)
    : files(std::move(data)), users(events, settings.nextUser),
      posts(users, events, settings.nextPost, settings.nextComment),
      chats(users, events, settings.nextMessage),
      notifications(users, posts, events, settings.nextNotification),
      groups(users, posts, events, settings.nextGroup) {
    posts.groupAccess([this](Id user, Id group) { return groups.canRead(user, group); },
                      [this](Id user, Id group) { return groups.canModerate(user, group); });
    events.listen([this](const Event& event) {
        std::ostringstream line;
        line << event.action << " actor=" << event.actor;
        if (event.receiver) line << " target=" << event.receiver;
        if (event.post) line << " post=" << event.post;
        if (event.subject) line << " subject=" << event.subject;
        try { files.appendActivity(line.str()); }
        catch (const DataError& error) {
            if (warnings_.empty() || warnings_.back() != error.what()) warnings_.push_back(error.what());
        }
    });
}
void Workspace::recover(const std::string& name, const std::function<void()>& load, bool existing) {
    if (!files.exists(name)) {
        if (existing) warnings_.push_back(name + " was missing. Its empty state will be rebuilt.");
        return;
    }
    try { load(); }
    catch (const std::exception& error) {
        std::string warning = error.what();
        try { warning += " Original copied to " + files.preserve(name) + "."; }
        catch (const std::exception& recoveryError) { writable_ = false; warning += " " + std::string(recoveryError.what()); }
        warnings_.push_back(std::move(warning));
    }
}
void Workspace::load(bool demo) {
    try { files.resumeSnapshot(); }
    catch (const std::exception& error) {
        writable_ = false;
        warnings_.push_back("The last save could not be recovered. " + std::string(error.what()));
    }
    const bool existing = files.exists("config.txt") || files.exists("users.dat") || files.exists("posts.dat") ||
        files.exists("follows.dat") || files.exists("messages.dat") || files.exists("groups.dat") ||
        files.exists("comments.dat") || files.exists("notifications.dat");
    recover("config.txt", [this] { settings = files.readSettings(); }, existing);
    const auto warningsBeforeAccounts = warnings_.size();
    recover("users.dat", [this] { users.loadAccounts(files); }, existing);
    if (warningsBeforeAccounts != warnings_.size()) {
        writable_ = false;
        warnings_.back() += " Saving is disabled to protect related data.";
    }
    recover("follows.dat", [this] { users.loadRelations(files); }, existing);
    recover("users_index.txt", [this] { users.loadIndex(files); }, existing);
    recover("groups.dat", [this] { groups.load(files); }, existing);
    recover("posts.dat", [this] { posts.loadPosts(files); }, existing);
    recover("comments.dat", [this] { posts.loadComments(files); }, existing);
    recover("tags.txt", [this] { posts.validateTags(files); }, existing);
    recover("messages.dat", [this] { chats.load(files); }, existing);
    recover("notifications.dat", [this] { notifications.load(files); }, existing);
    if (!existing && demo && writable_) { seed(); save(); seeded_ = true; }
}
void Workspace::save() const {
    if (!writable_) throw DataError("Saving is disabled because a recovery copy could not be made.");
    files.writeSnapshot([this](const FileManager& snapshot) {
        users.save(snapshot);
        posts.save(snapshot);
        chats.save(snapshot);
        notifications.save(snapshot);
        groups.save(snapshot);
        std::ostringstream config;
        config << settings;
        snapshot.text("config.txt", config.str());
    });
    if (warnings_.empty()) cleanImages();
}
void Workspace::eraseAccount(Id id) {
    for (const auto group : groups.eraseAccount(id)) {
        for (const auto post : posts.eraseGroup(group)) notifications.removePost(post);
    }
    for (const auto post : posts.eraseAccount(id)) notifications.removePost(post);
    chats.removeAccount(id);
    notifications.removeAccount(id);
    users.erase(id);
    session.close(id);
}
void Workspace::eraseGroup(Id actor, Id group) {
    groups.deleteStudy(actor, group);
    for (const auto post : posts.eraseGroup(group)) notifications.removePost(post);
}
bool Workspace::tick(double now) {
    const auto expired = posts.expire(now);
    for (const auto post : expired) notifications.removePost(post);
    return chats.advance(now) || !expired.empty();
}
void Workspace::finish(double now) {
    for (const auto post : posts.expire(now + 5)) notifications.removePost(post);
    if (writable_) save();
}
namespace {
struct ProfileSummary {
    const Account& account;
    std::size_t posts, followers, following, streak;
};
std::ostream& operator<<(std::ostream& out, const ProfileSummary& value) {
    return out << "FASTagram profile\n" << value.account.display() << " (@" << value.account.username()
        << ")\nRole: " << value.account.role() << "\nBio: " << value.account.bio()
        << "\nPosts: " << value.posts << "\nFollowers: " << value.followers << "\nFollowing: " << value.following
        << "\nCurrent posting streak: " << value.streak << " days\n";
}
}
std::string Workspace::exportProfile(Id user) const {
    const auto& account = users.require(user);
    const std::string name = "export_" + account.username() + ".txt";
    std::ostringstream output;
    output << ProfileSummary{account, posts.profile(user, user).size(), users.connected(user, true).size(),
                            users.connected(user, false).size(), groups.streak(user).current()};
    files.text(name, output.str());
    return (files.directory() / name).u8string();
}
void Workspace::cleanImages() const {
    std::set<std::string> postImages, avatars, messageImages;
    for (const auto& item : posts.all()) for (const auto& image : item.second->images()) postImages.insert(image);
    for (const auto& user : users.all()) if (!user.second->avatar().empty()) avatars.insert(user.second->avatar());
    for (const auto& chat : chats.all()) {
        for (const auto& message : chat.second.messages()) {
            if (!message->image().empty()) messageImages.emplace(message->image());
        }
    }
    const auto sweep = [this](const char* folder, const std::set<std::string>& live) {
        namespace fs = std::filesystem;
        std::error_code error;
        const auto directory = files.directory() / "images" / folder;
        fs::directory_iterator cursor(directory, error), end;
        while (!error && cursor != end) {
            const auto path = cursor->path();
            const auto name = path.filename().u8string();
            if (name.rfind("img-", 0) == 0 && path.extension() == ".png" && !live.count(name)) {
                std::error_code ignored;
                if (cursor->is_regular_file(ignored)) fs::remove(path, ignored);
            }
            cursor.increment(error);
        }
    };
    sweep("posts", postImages); sweep("avatars", avatars); sweep("messages", messageImages);
}
void Workspace::seed() {
    const auto ayesha = users.create(AccountType::Student, "ayesha", "Ayesha Rehman", "campus26", "i26-1001");
    const auto hamza = users.create(AccountType::Student, "hamza.k", "Hamza Khan", "campus26", "i26-1002");
    const auto faculty = users.create(AccountType::Faculty, "prof.sara", "Prof. Sara Ahmed", "campus26");
    const auto society = users.create(AccountType::Society, "robotics", "Robotics Society", "campus26");
    users.create(AccountType::Admin, "campus.admin", "Campus Admin", "campus26");
    users.create(AccountType::Bot, "practice.bot", "Practice Partner", "internal-bot");
    users.edit(ayesha, "Ayesha Rehman", "CS student. Mostly here for the robotics lab and campus coffee.", "", false);
    users.edit(hamza, "Hamza Khan", "OOP, badminton and study groups.", "", false);
    users.edit(society, "Robotics Society", "Build, program and test robots with us in the engineering lab.", "", false);
    users.follow(ayesha, hamza);
    users.follow(ayesha, society);
    groups.joinSociety(ayesha, society);
    groups.joinSociety(hamza, society);
    groups.role(society, groups.society(society)->id(), ayesha, GroupRole::Moderator);
    PostDraft item;
    item.type = PostType::Notice;
    item.caption = "The library will stay open until 8 PM during project week. Bring your student ID. #campus";
    posts.create(faculty, item);
    item.type = PostType::Text;
    item.caption = "Anyone up for an OOP revision session on Thursday? I'll bring notes on polymorphism. #study @ayesha";
    const auto notes = posts.create(hamza, item);
    posts.addComment(ayesha, notes, 0, "Count me in. Let's meet by the library.");
    item.type = PostType::Poll;
    item.caption = "What should we cover in the next Robotics Society workshop? #robotics";
    item.options = {"Line following", "Arduino basics", "Computer vision"};
    const auto poll = posts.create(society, item);
    posts.vote(ayesha, poll, 0);
    PostDraft lost;
    lost.type = PostType::LostFound;
    lost.title = "Blue USB drive";
    lost.place = "Lab 2";
    lost.caption = "Found near the front desk. Message me if it belongs to you. #campus";
    lost.found = true;
    posts.create(hamza, lost);
    const auto group = groups.createStudy(hamza, "OOP Revision");
    groups.invite(hamza, group, ayesha);
    item = {};
    item.group = group;
    item.caption = "Let's use this space to compare our class diagrams before Thursday.";
    posts.create(hamza, item);
}
}
