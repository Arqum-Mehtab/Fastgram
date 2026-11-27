#include "core/Error.h"
#include "core/RollNumber.h"
#include "core/Session.h"
#include "core/TextParser.h"
#include "models/Bot.h"
#include "models/CarouselPost.h"
#include "models/ImageMessage.h"
#include "models/LostFoundPost.h"
#include "models/PhotoPost.h"
#include "models/PollPost.h"
#include "services/FileManager.h"
#include "services/ImageFilter.h"
#include "services/ImageStore.h"
#include "services/SearchEngine.h"
#include "services/UserManager.h"
#include "services/Workspace.h"
#include <chrono>
#include <filesystem>
#include <iostream>
#include <set>
#include <stdexcept>

namespace {
using namespace ftg;
void check(bool result, const char* what) {
    if (!result) throw std::runtime_error(what);
}
template<class Exception, class Operation>
void rejects(Operation operation, const char* what) {
    try { operation(); } catch (const Exception&) { return; }
    throw std::runtime_error(what);
}
class TempData {
public:
    TempData() : path(std::filesystem::temp_directory_path() /
        ("fastagram-test-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()))) {
        if (!std::filesystem::create_directory(path)) throw std::runtime_error("Could not isolate test data");
    }
    ~TempData() { std::error_code ignored; std::filesystem::remove_all(path, ignored); }
    std::filesystem::path path;
};

void accounts() {
    TempData temp;
    FileManager files(temp.path);
    Settings settings;
    EventBus bus;
    UserManager users(bus, settings.nextUser);
    check(RollNumber("I26-1234").value() == "i26-1234", "Roll normalization");
    rejects<RuleError>([] { RollNumber bad("26i-1234"); }, "Invalid roll accepted");
    rejects<RuleError>([&] { users.create(AccountType::Student, "", "Uma", "validpass", "i26-1234"); }, "Empty username accepted");
    rejects<RuleError>([&] { users.create(AccountType::Student, "uma", " ", "validpass", "i26-1234"); }, "Empty display accepted");
    rejects<RuleError>([&] { users.create(AccountType::Student, "uma", "Uma", "short", "i26-1234"); }, "Short password accepted");
    const auto student = users.create(AccountType::Student, "Uma", "Uma", "student-pass", "i26-1234");
    const auto faculty = users.create(AccountType::Faculty, "prof", "Professor", "faculty-pass");
    const auto society = users.create(AccountType::Society, "robotics", "Robotics", "society-pass");
    const auto admin = users.create(AccountType::Admin, "admin", "Admin", "admin-pass");
    const auto bot = users.create(AccountType::Bot, "bot", "Bot", "bot-secret");
    rejects<RuleError>([&] { users.create(AccountType::Student, "UMA", "Other", "other-pass", "i26-0001"); }, "Duplicate username accepted");
    rejects<RuleError>([&] { users.create(AccountType::Student, "other", "Other", "other-pass", "I26-1234"); }, "Duplicate roll accepted");
    rejects<RuleError>([&] { users.login("uma", "incorrect"); }, "Incorrect password accepted");
    rejects<RuleError>([&] { users.login("bot", "bot-secret"); }, "Bot password login accepted");
    check(!users.require(student).canNotice() && users.require(faculty).canNotice() &&
        users.require(society).canNotice() && users.require(admin).canDeletePost(student), "Role permissions");
    check(!users.require(faculty).canDeletePost(student), "Faculty gained moderation");
    const std::pair<Id, const char*> roles[] = {
        {student,"Student"}, {faculty,"Faculty"}, {society,"Society"}, {admin,"Admin"}, {bot,"Practice bot"}
    };
    for (const auto& [id, label] : roles) {
        const Account* account = users.get(id);
        check(account && std::string(account->role()) == label, "Wrong polymorphic role badge");
    }
    Session session;
    session.open(users.login("UMA", "student-pass"));
    session.open(users.login("prof", "faculty-pass"));
    session.switchTo(student);
    check(session.active() == student && session.accounts().size() == 2, "Open account switching");
    session.close(student);
    rejects<RuleError>([&] { session.switchTo(student); }, "Logged-out account resumed");
    users.edit(student, "Uma Khan", "Robotics student", "avatar.png", true);
    users.follow(faculty, student);
    check(!users.visible(faculty, student, true) && users.visible(faculty, student, false), "Private content visibility");
    users.answer(student, faculty, true);
    check(users.visible(faculty, student, true), "Approved follower cannot see content");
    users.save(files);
    check(files.readText("users.dat").find("student-pass") == std::string::npos, "Plaintext password persisted");
    Settings reloadedSettings;
    UserManager reloaded(bus, reloadedSettings.nextUser);
    reloaded.loadAccounts(files);
    reloaded.loadRelations(files);
    reloaded.loadIndex(files);
    check(reloaded.login("uma", "student-pass") == student && reloaded.require(student).display() == "Uma Khan" &&
        reloaded.visible(faculty, student, true), "Account restart round trip");
    check(reloaded.require(student).avatar() == "avatar.png" && reloaded.require(student).bio() == "Robotics student",
        "Profile details lost after restart");
    check(dynamic_cast<const Bot*>(reloaded.get(bot)) && reloaded.require(society).type() == AccountType::Society &&
        reloaded.require(admin).type() == AccountType::Admin, "Derived account tag round trip");

    const auto valid = files.readText("users.dat");
    for (auto offset : {0u, 4u, 12u}) {
        auto corrupt = valid;
        corrupt.at(offset) = static_cast<char>(127);
        files.text("users.dat", corrupt);
        rejects<DataError>([&] { reloaded.loadAccounts(files); }, "Damaged account file accepted");
        check(reloaded.all().size() == 5, "Failed read modified in-memory accounts");
    }
    files.text("users.dat", valid.substr(0, valid.size() - 1));
    rejects<DataError>([&] { reloaded.loadAccounts(files); }, "Truncated account file accepted");
    const auto preserved = files.preserve("users.dat");
    check(files.readText(preserved).size() + 1 == valid.size(), "Recovery copy missing");
}

void posts() {
    TempData temp;
    Workspace app(temp.path);
    app.load(false);
    auto& users = app.users;
    const auto a = users.create(AccountType::Student, "asha", "Asha", "studentpass", "i26-2001");
    const auto b = users.create(AccountType::Student, "bilal", "Bilal", "studentpass", "i26-2002");
    const auto c = users.create(AccountType::Student, "cecil", "Cecil", "studentpass", "i26-2003");
    const auto admin = users.create(AccountType::Admin, "admin", "Admin", "adminpass");
    const Time now(1800000000);
    PostDraft text; text.caption = "OOP lab #Campus with @bilal. #campus";
    const auto post = app.posts.create(a, text, Time(now.seconds() - 240));
    check(app.posts.get(post)->time().label(now) == "4 min ago", "Time label");
    check(app.posts.get(post)->time() < now && now - app.posts.get(post)->time() == 240, "Time operators");
    check(Time(now.seconds()-59).label(now) == "Just now" && Time(now.seconds()-60).label(now) == "1 min ago" &&
        Time(now.seconds()-3599).label(now) == "59 min ago", "Relative time boundaries");
    check(now.dateTime().size() == 19 && now.dateTime()[10] == ' ', "Absolute time format");
    text.caption.clear();
    rejects<RuleError>([&] { app.posts.create(a, text); }, "Empty text accepted");
    text.caption.assign(201, 'c');
    rejects<RuleError>([&] { app.posts.create(a, text); }, "Long caption accepted");
    text.caption.assign(200, 'c');
    check(app.posts.create(a, text, now) != post, "Maximum length text failed");
    PostDraft photo; photo.type = PostType::Photo; photo.images = {"photo.png"}; photo.caption = "Square";
    const auto photoId = app.posts.create(a, photo, now);
    PostDraft carousel; carousel.type = PostType::Carousel; carousel.images = {"a.png","b.png","c.png","d.png","e.png"};
    const auto carouselId = app.posts.create(a, carousel, now);
    check((*dynamic_cast<const CarouselPost*>(app.posts.get(carouselId)))[4] == "e.png", "Carousel order");
    carousel.images.push_back("f.png");
    rejects<RuleError>([&] { app.posts.create(a, carousel); }, "Six-picture carousel accepted");
    PostDraft poll; poll.type = PostType::Poll; poll.caption = "Choose a study slot"; poll.options = {"Monday", "Friday"};
    const auto pollId = app.posts.create(a, poll, now);
    app.posts.vote(b, pollId, 1);
    check(app.posts.get(pollId)->votes(1) == 1, "Poll tally");
    rejects<RuleError>([&] { app.posts.vote(b, pollId, 0); }, "Double vote accepted");
    rejects<RuleError>([&] { app.posts.vote(c, pollId, 3); }, "Invalid option accepted");
    auto optionBounds = poll;
    optionBounds.options = {"One"};
    rejects<RuleError>([&] { app.posts.create(a, optionBounds); }, "One-option poll accepted");
    optionBounds.options = {"One", "Two", "Three", "Four", "Five"};
    rejects<RuleError>([&] { app.posts.create(a, optionBounds); }, "Five-option poll accepted");
    optionBounds.options.pop_back();
    const auto fourOptionId = app.posts.create(a, optionBounds, Time(now.seconds()-1));
    app.posts.vote(c, fourOptionId, 3);
    check(app.posts.get(fourOptionId)->votes(3) == 1, "Fourth poll option unavailable");
    const SearchEngine search(users, app.posts);
    check(search.people(b, "AsH").size() == 1 && search.captions(b, "OOP").size() == 1, "Live query normalization");
    check(search.tags(b, "#camp").size() == 1 && app.posts.tagged(b, "CAMPUS").size() == 1, "Tag index and deduplication");
    check(TextParser::links("OOP with @bilal.")[0].token == "bilal", "Mention punctuation");
    check(textLength(u8"café") == 4, "UTF-8 limit counted bytes");
    rejects<RuleError>([] { textLength("\xc0\x80"); }, "Invalid UTF-8 accepted");
    check(app.posts.home(b, FeedSort::Newest).empty(), "Unfollowed post in Home");
    users.follow(b, a);
    check(app.posts.home(b, FeedSort::Newest).front()->id() == pollId, "Newest ordering");
    check(users.connected(b,false) == std::vector<Id>{a} && users.connected(a,true) == std::vector<Id>{b},
        "Follow lists disagree with feed");
    users.follow(b,a);
    check(users.connected(b,false).empty() && users.connected(a,true).empty() && app.posts.home(b,FeedSort::Newest).empty(),
        "Unfollow left a count or feed entry");
    users.follow(b,a);
    PostDraft own; own.caption = "Personal reminder";
    const auto ownId = app.posts.create(b, own, Time(now.seconds()+1));
    check(app.posts.home(b, FeedSort::Newest).front()->id() == ownId &&
        app.posts.home(b, FeedSort::Following).front()->id() == pollId, "Following sort included viewer's post");
    app.posts.erase(b, ownId, 0);
    app.tick(5);
    app.posts.like(b, post, true);
    app.posts.like(b, post, true);
    check(app.posts.get(post)->likeCount() == 1 && app.posts.home(b, FeedSort::MostLiked).front()->id() == post, "Likes and sorting");
    app.posts.like(b, post, false);
    check(!app.posts.get(post)->liked(b), "Unlike did not remove the like");
    users.toggle(b, a, Relation::Mute);
    check(app.posts.explore(b).empty() && app.posts.home(b, FeedSort::Newest).empty(), "Mute leaked posts");
    users.toggle(b, a, Relation::Mute);
    const auto root = app.posts.addComment(b, post, 0, "Study together?");
    const auto child = app.posts.addComment(a, post, root, "Definitely.");
    const auto grandchild = app.posts.addComment(c, post, child, "Can I join?");
    app.posts.likeComment(b, child, true);
    app.save();
    {
        Workspace snapshot(temp.path);
        snapshot.load(false);
        check(snapshot.posts.comment(child)->likeCount() == 1, "Reply like count lost on reload");
        snapshot.posts.likeComment(b, child, false);
        snapshot.save();
        Workspace unliked(temp.path);
        unliked.load(false);
        check(unliked.posts.comment(child)->likeCount() == 0, "Reply unlike lost on reload");
    }
    check(app.posts.comment(child)->liked(b) && app.posts.replies(a, post, child).front()->id() == grandchild, "Nested and liked reply");
    users.toggle(a, b, Relation::Restrict);
    check(app.posts.replies(c, post, 0).empty() && app.posts.replies(a, post, 0).size() == 1, "Restricted comment visibility");
    rejects<RuleError>([&] { app.posts.deleteComment(c, root); }, "Someone else's comment deleted");
    app.posts.deleteComment(b, root);
    check(app.posts.comment(child)->parent() == 0, "Child reply orphaned after parent deletion");
    rejects<RuleError>([&] { app.posts.edit(b, post, "overwrite"); }, "Outsider edited post");
    rejects<RuleError>([&] { app.posts.erase(b, post, 9); }, "Outsider deleted post");
    app.posts.edit(a, post, "OOP lab #Revised");
    check(app.posts.tagged(b, "campus").empty() && app.posts.tagged(b, "revised").size() == 1, "Caption tag edit");

    app.posts.erase(admin, post, 10);
    check(!app.posts.get(post) && app.posts.tagged(b, "revised").empty(), "Soft delete remained in feed/index");
    rejects<RuleError>([&] { app.posts.undo(b, post, 11); }, "Other user undid a deletion");
    app.posts.undo(admin, post, 14.999);
    check(app.posts.get(post) && app.posts.comment(child), "Undo did not restore post and comments");
    app.posts.erase(a, post, 20);
    rejects<RuleError>([&] { app.posts.undo(a, post, 25); }, "Expired deletion was undoable");
    check(app.tick(25) && !app.posts.comment(child), "Expiry did not purge comments");
    users.edit(a, "Asha", "Private account", "", true);
    users.follow(c, a);
    check(users.visible(c, a, false) && !users.visible(c, a, true) &&
        search.captions(c, "Square").empty() && app.posts.explore(c).empty(), "Privacy result mismatch");
    check(app.posts.profile(c,a).empty() && app.posts.home(c,FeedSort::Following).empty(), "Pending request exposed profile or feed");
    rejects<RuleError>([&] { app.posts.requireVisible(c,photoId); }, "Pending request exposed a direct post");
    users.answer(a, c, false);
    check(!users.has(c, a, Relation::Pending), "Decline retained the pending request");
    users.follow(c, a);
    users.answer(a, c, true);
    check(users.connected(c, false) == std::vector<Id>{a} && users.connected(a, true).size() == 2 &&
        !app.posts.home(c, FeedSort::Following).empty() &&
        app.notifications.list(c).front()->kind() == EventKind::Accepted, "Accepted request failed to link both accounts");
    check(app.posts.requireVisible(c, photoId).id() == photoId && app.posts.explore(c).empty(), "Approved visibility or public grid");
    check(!app.posts.profile(c,a).empty() && search.captions(c,"Square").size()==1, "Approved follower lost profile or caption results");
    users.toggle(a, b, Relation::Block);
    check(!users.has(b, a, Relation::Follow) && search.people(b, "asha").empty() &&
        !users.visible(a, b, false), "Block did not hide both accounts and break follows");
    check(search.people(a,"bilal").empty() && app.posts.profile(b,a).empty() && app.posts.home(b,FeedSort::Newest).empty() &&
        search.captions(b,"Square").empty(), "Block left profile, feed, or search results accessible");
    app.save();
    Workspace restored(temp.path);
    restored.load(false);
    check(restored.warnings().empty(), "Clean data produced startup warnings");
    check(dynamic_cast<const PhotoPost*>(restored.posts.get(photoId)) &&
        dynamic_cast<const CarouselPost*>(restored.posts.get(carouselId)) &&
        dynamic_cast<const PollPost*>(restored.posts.get(pollId)), "Derived post types did not round-trip");
    check(restored.posts.get(pollId)->votes(1) == 1 && restored.users.blocked(a, b), "Poll or block lost after restart");
}

void communication() {
    TempData temp;
    Workspace app(temp.path);
    app.load(false);
    const auto a = app.users.create(AccountType::Student, "asha", "Asha", "studentpass", "i26-2001");
    const auto b = app.users.create(AccountType::Student, "bilal", "Bilal", "studentpass", "i26-2002");
    const auto bot = app.users.create(AccountType::Bot, "practice", "Practice", "not-user-access");
    app.users.follow(b, a);
    PostDraft post; post.caption = "Meet at the lab.";
    const auto id = app.posts.create(a, post);
    app.posts.like(b, id, true);
    const auto comment = app.posts.addComment(b, id, 0, "I'll be there.");
    app.posts.addComment(a, id, comment, "Perfect.");
    check(app.notifications.unread(a) == 3 && app.notifications.unread(b) == 1, "Missing event notifications");
    const auto notifications = app.notifications.list(a);
    check(notifications.front()->destination() == Destination::Post &&
        notifications.back()->destination() == Destination::Profile, "Notification navigation targets");
    app.notifications.read(a, notifications.front()->id());
    check(app.notifications.unread(a) == 2, "Individual mark-read");
    app.notifications.readAll(a);
    check(app.notifications.unread(a) == 0, "Mark-all-read");

    app.chats.send(a, b, MessageKind::Text, "Hello from campus", 0);
    check(app.chats.conversation(a, b)->latest().delivery() == Delivery::Sent && app.chats.inbox(b).size() == 1, "Sent or inbox");
    check(app.tick(.5) && app.chats.conversation(a, b)->latest().delivery() == Delivery::Delivered, "Delivered state");
    check(app.chats.seen(b, a) && app.chats.conversation(a, b)->latest().delivery() == Delivery::Seen, "Seen state");
    check(app.chats.inbox(b).front().second->unread(b) == 0, "Unread not cleared");
    app.chats.send(a, b, MessageKind::Image, "image.png", 1);
    check(app.chats.conversation(a, b)->latest().summary() == "[Photo]", "Image summary");
    app.chats.send(a, bot, MessageKind::Text, "study", 2);
    app.tick(3);
    check(app.chats.conversation(a, bot)->messages().size() == 1, "Bot replied before its delay");
    app.tick(3.7);
    check(app.chats.conversation(a, bot)->messages().size() == 2 && app.chats.conversation(a, bot)->latest().sender() == bot,
          "Delayed bot reply");
    app.chats.send(a, bot, MessageKind::Image, "camera.png", 4.1);
    app.save();

    Workspace restored(temp.path);
    restored.load(false);
    check(restored.notifications.unread(a) == 1, "Read state or bot notification was lost");
    const auto* conversation = restored.chats.conversation(a, b);
    check(conversation->messages().front()->delivery() == Delivery::Seen &&
        dynamic_cast<const ImageMessage*>(&conversation->latest()), "Message type or state changed after restart");
    restored.tick(1.7);
    check(restored.chats.conversation(a, bot)->messages().size() == 4 &&
        restored.chats.conversation(a, bot)->latest().summary().find("Photo received") != std::string::npos,
        "Pending bot response did not survive restart or repeated an old reply");
    restored.users.toggle(a, b, Relation::Block);
    check(!restored.chats.conversation(a, b) && restored.notifications.list(b).empty(), "Block left chat or notifications visible");
    rejects<RuleError>([&] { restored.chats.send(b, a, MessageKind::Text, "blocked", 3); }, "Blocked chat send accepted");
    restored.notifications.clear(a);
    check(restored.notifications.list(a).empty(), "Clear notifications");
    restored.save();
    Workspace cleared(temp.path);
    cleared.load(false);
    check(cleared.notifications.list(a).empty(), "Cleared notifications reappeared");
    const auto log = restored.files.readText("activity.log");
    check(log.find("post.liked") != std::string::npos && log.find("comment.replied") != std::string::npos &&
        log.find("message.sent") != std::string::npos, "Activity events were not appended");
}

void campus() {
    TempData temp;
    Workspace app(temp.path);
    app.load(false);
    const auto a = app.users.create(AccountType::Student, "asha", "Asha", "studentpass", "i26-2001");
    const auto b = app.users.create(AccountType::Student, "bilal", "Bilal", "studentpass", "i26-2002");
    const auto c = app.users.create(AccountType::Student, "cecil", "Cecil", "studentpass", "i26-2003");
    const auto faculty = app.users.create(AccountType::Faculty, "prof", "Prof", "faculty-pass");
    const auto society = app.users.create(AccountType::Society, "robotics", "Robotics", "society-pass");
    PostDraft notice; notice.type = PostType::Notice; notice.caption = "Lab hours changed.";
    rejects<RuleError>([&] { app.posts.create(a, notice); }, "A student published a notice");
    const auto pinned = app.posts.create(faculty, notice);
    check(app.posts.home(a, FeedSort::Following).front()->id() == pinned &&
        app.notifications.list(a).front()->kind() == EventKind::Notice, "Notice pin or notification");
    PostDraft lost; lost.type = PostType::LostFound; lost.title = "Tote"; lost.place = "Lab 2";
    const auto item = app.posts.create(a, lost);
    rejects<RuleError>([&] { app.posts.claim(b, item); }, "Outsider claimed a lost item");
    app.posts.claim(a, item);
    check(app.posts.get(item)->state().find("Claimed") == 0, "Claim transition failed");
    app.groups.joinSociety(a, society);
    app.groups.joinSociety(b, society);
    app.groups.leaveSociety(b, society);
    check(app.groups.society(society)->contains(a) && !app.groups.society(society)->contains(b), "Society membership");
    const auto group = app.groups.createStudy(a, "OOP track");
    app.groups.invite(a, group, b);
    rejects<RuleError>([&] { app.groups.invite(b, group, c); }, "Ordinary member could invite");
    app.groups.role(a, group, b, GroupRole::Moderator);
    app.groups.invite(b, group, c);
    rejects<RuleError>([&] { app.groups.role(b, group, c, GroupRole::Moderator); }, "Moderator changed roles");
    PostDraft groupPost; groupPost.caption = "Private notes #secret"; groupPost.group = group;
    const auto notes = app.posts.create(c, groupPost);
    check(app.posts.groupFeed(b, group).front()->id() == notes && app.posts.groupFeed(faculty, group).empty() &&
        app.posts.tagged(b, "secret").empty() && app.posts.mayDelete(b, *app.posts.get(notes)), "Group access or moderator permission");
    rejects<RuleError>([&] { app.posts.create(faculty, groupPost); }, "Outsider published to group");
    const Time now = Time::now();
    PostDraft ordinary; ordinary.caption = "Study note";
    app.posts.create(a, ordinary, Time(now.seconds() - 86400));
    app.posts.create(a, ordinary, Time(now.seconds() - 2 * 86400));
    check(app.groups.streak(a).current(now) == 3 && app.groups.badges(a).size() == 2, "Streak and badges");
    const auto dependent = app.posts.addComment(a, pinned, 0, "Noted");
    app.users.follow(b, a);
    app.chats.send(a, b, MessageKind::Text, "Meeting canceled", 0);
    const auto exported = app.exportProfile(a);
    check(!exported.empty() && app.files.readText("export_asha.txt").find("Followers: 1") != std::string::npos, "Profile export");
    app.save();

    Workspace restored(temp.path);
    restored.load(false);
    check(restored.groups.society(society)->contains(a) && restored.groups.get(group)->role(b) == GroupRole::Moderator &&
        restored.groups.streak(a).best() == 3 && dynamic_cast<const LostFoundPost*>(restored.posts.get(item)),
        "Campus data lost after restart");
    restored.eraseAccount(a);
    check(!restored.users.get(a) && !restored.posts.get(item) && !restored.posts.get(notes) &&
        !restored.posts.comment(dependent) && !restored.groups.get(group) &&
        !restored.groups.society(society)->contains(a) && !restored.chats.conversation(a, b) &&
        restored.users.connected(b, false).empty(), "Account cascade left dependencies");
    restored.save();

    Workspace afterDelete(temp.path);
    afterDelete.load(false);
    check(!afterDelete.users.named("asha") && afterDelete.posts.campus(b, false).empty(), "Deleted account or posts reappeared");
}

void recovery() {
    TempData temp;
    {
        Workspace app(temp.path);
        app.load(false);
        const auto user = app.users.create(AccountType::Student, "asha", "Asha", "studentpass", "i26-2001");
        PostDraft post; post.caption = "Data check #persistent";
        app.posts.create(user, post);
        app.settings.width = 720; app.settings.height = 680; app.settings.dark = true;
        app.save();
        app.files.text("tags.txt", "#bad 100\n");
        app.files.text("messages.dat", "FTG1");
        std::filesystem::remove(temp.path / "notifications.dat");
    }
    Workspace recovered(temp.path);
    recovered.load(false);
    check(recovered.warnings().size() == 3, "Missing and corrupted files did not yield three recovery notices");
    check(recovered.files.exists("messages.dat.damaged-1") && recovered.files.exists("tags.txt.damaged-1"), "Original data not preserved");
    check(recovered.settings.dark && recovered.settings.width == 720 && recovered.settings.height == 680, "Readable settings lost");
    check(recovered.posts.tagged(1, "persistent").size() == 1, "Tag index not rebuilt");
    recovered.save();
    Workspace again(temp.path);
    again.load(false);
    check(again.warnings().empty(), "Rewritten records are still damaged");
    const auto committed = temp.path / ".fastagram-committed";
    std::filesystem::create_directory(committed);
    for (const auto* name : {"config.txt", "users.dat", "users_index.txt", "follows.dat", "groups.dat",
                             "posts.dat", "comments.dat", "tags.txt", "messages.dat", "notifications.dat"})
        std::filesystem::copy_file(temp.path / name, committed / name);
    again.files.text("users.dat", "interrupted replacement");
    Workspace replayed(temp.path);
    replayed.load(false);
    check(replayed.warnings().empty() && replayed.users.named("asha") && !std::filesystem::exists(committed),
        "A committed snapshot did not repair the interrupted replacement");
    const auto original = replayed.files.readText("users.dat");
    for (auto offset : {0u, 4u, 12u}) {
        auto damaged = original;
        damaged.at(offset) = static_cast<char>(127);
        replayed.files.text("users.dat", damaged);
        Workspace protectedData(temp.path);
        protectedData.load(false);
        check(!protectedData.warnings().empty(), "Corrupted user table started silently");
        rejects<DataError>([&] { protectedData.save(); }, "Recovery overwrote an unreadable user table");
        check(protectedData.files.readText("users.dat") == damaged, "Damaged user data was changed");
    }
}

void writeRestartFixture(const std::filesystem::path& directory) {
    check(std::filesystem::is_directory(directory) && std::filesystem::is_empty(directory),
        "Restart fixture requires a new empty directory");
    Workspace app(directory);
    app.load(true);
    const auto a = app.users.login("ayesha", "campus26");
    const auto b = app.users.login("hamza.k", "campus26");
    const auto faculty = app.users.login("prof.sara", "campus26");
    const auto admin = app.users.login("campus.admin", "campus26");
    OwnedImage swatch(GenImageColor(32, 32, BLUE));
    ImageStore store(directory, directory);
    PostDraft photo;
    photo.type = PostType::Photo;
    photo.caption = "Process restart photo #roundtrip";
    photo.images = {store.save(ImageFolder::Posts, swatch)};
    const auto id = app.posts.create(a, photo);
    app.posts.like(b, id, true);
    app.posts.like(b, id, true);
    const auto comment = app.posts.addComment(b, id, 0, "First");
    const auto reply = app.posts.addComment(a, id, comment, "Second");
    app.posts.likeComment(b, reply, true);
    PostDraft carousel = photo;
    carousel.type = PostType::Carousel;
    carousel.caption = "Ordered panels #roundtrip";
    for (int i = 1; i < 5; ++i) carousel.images.push_back(store.save(ImageFolder::Posts, swatch));
    app.posts.create(a, carousel);
    app.users.edit(a, "Ayesha Test", "Study group organizer", store.save(ImageFolder::Avatars, swatch), true);
    app.users.follow(b, a);
    app.users.answer(a, b, true);
    app.users.follow(faculty, a);
    app.users.toggle(admin, faculty, Relation::Block);
    app.users.toggle(admin, a, Relation::Mute);
    app.users.toggle(a, faculty, Relation::Restrict);
    app.chats.send(a, b, MessageKind::Text, "See you in class", 0);
    app.chats.send(b, a, MessageKind::Image, store.save(ImageFolder::Messages, swatch), 1);
    app.tick(2);
    app.finish(3);
}

void readRestartFixture(const std::filesystem::path& directory) {
    Workspace app(directory);
    app.load(false);
    check(app.warnings().empty() && !app.seededDemo(), "Restart failed to load the writer's data");
    const auto a = app.users.login("ayesha", "campus26"), b = app.users.login("hamza.k", "campus26");
    const auto faculty = app.users.login("prof.sara", "campus26"), admin = app.users.login("campus.admin", "campus26");
    const auto& profile = app.users.require(a);
    check(profile.display() == "Ayesha Test" && profile.bio() == "Study group organizer" && profile.isPrivate() &&
        std::filesystem::is_regular_file(directory / "images" / "avatars" / profile.avatar()), "Edited profile or avatar lost");
    std::set<AccountType> accounts;
    std::set<EventKind> notifications;
    for (const auto& entry : app.users.all()) {
        accounts.insert(entry.second->type());
        for (const auto* n : app.notifications.list(entry.first)) {
            notifications.insert(n->kind());
            if (n->destination() == Destination::Post) app.posts.requireVisible(entry.first, n->post());
            else if (n->destination() == Destination::Chat)
                check(app.chats.conversation(entry.first, n->actor()) != nullptr, "Message notification lost its chat");
            else app.users.require(n->actor());
        }
    }
    check(accounts.size() == 5 && notifications.size() == 8, "Lost a concrete account or notification type");
    std::set<PostType> posts;
    for (const auto& entry : app.posts.all()) posts.insert(entry.second->type());
    check(posts.size() == 6, "Lost a concrete post type on restart");
    const auto tagged = app.posts.tagged(b, "roundtrip");
    check(tagged.size() == 2 && tagged[0]->images().size() == 5 && tagged[1]->liked(b) &&
        tagged[1]->likeCount() == 1, "Saved carousel, hashtag or single photo like missing");
    for (const auto& image : tagged[0]->images())
        check(std::filesystem::is_regular_file(directory / "images" / "posts" / image), "Missing carousel image");
    const auto roots = app.posts.replies(b, tagged[1]->id(), 0);
    check(roots.size() == 1, "Missing top-level comment");
    const auto replies = app.posts.replies(b, tagged[1]->id(), roots.front()->id());
    check(replies.size() == 1 && replies.front()->liked(b), "Missing nested reply or like");
    check(app.users.has(b,a,Relation::Follow) && app.users.has(faculty,a,Relation::Pending) &&
        app.users.blocked(admin,faculty) && app.users.has(admin,a,Relation::Mute) &&
        app.users.has(a,faculty,Relation::Restrict), "Stored social graph changed");
    check(app.posts.tagged(faculty,"roundtrip").empty() && !app.posts.profile(b,a).empty(), "Private posts leaked or disappeared");
    const auto* chat = app.chats.conversation(b,a);
    check(chat && chat->messages().size() == 2 && chat->messages().front()->summary() == "See you in class" &&
        chat->latest().summary() == "[Photo]" && chat->unread(a) == 1 && chat->unread(b) == 1 &&
        std::filesystem::is_regular_file(directory / "images" / "messages" / chat->latest().image()), "Chat content, photo or unread counts lost");
    const auto society = app.users.login("robotics","campus26");
    check(app.groups.society(society) && app.groups.society(society)->role(a) == GroupRole::Moderator &&
        app.posts.all().size() > app.posts.explore(faculty).size(), "Group role or visibility lost");
}

void images() {
    const auto root = std::filesystem::temp_directory_path();
    TempData temp;
    const auto sourcePath = temp.path / "sample.jpg";
    OwnedImage source(GenImageColor(90, 60, RED));
    ImageDrawRectangle(&source.get(), 45, 0, 45, 60, BLUE);
    check(ExportImage(source.get(), sourcePath.string().c_str()), "Could not create JPEG fixture");
    const auto original = ImageStore::load(sourcePath);
    const auto copy = original;
    check(copy.get().data != original.get().data, "Image copy shared pixels");
    OwnedImage assigned;
    assigned = original;
    check(assigned.get().data != original.get().data && copy.get().data != assigned.get().data, "Image assignment shared pixels");
    auto square = ImageStore::square(original, 1, 0, .5f, 24);
    check(square.get().width == 24 && square.get().height == 24 && original.get().width == 90, "Square crop or max side");
    const auto color = GetImageColor(square.get(), 12, 12);
    check(color.b > color.r, "Crop anchor did not select the right part");
    for (auto kind : {FilterKind::Grayscale, FilterKind::Brightness, FilterKind::Contrast, FilterKind::Blur}) {
        const auto sample = [kind](float strength) {
            OwnedImage fixture(GenImageColor(64, 64, Color{60, 80, 110, 255}));
            ImageDrawRectangle(&fixture.get(), 32, 0, 32, 64, Color{210, 150, 30, 255});
            ImageFilter(kind, strength)(fixture);
            return ColorToInt(GetImageColor(fixture.get(), 30, 32));
        };
        check(sample(0) != sample(.35f) && sample(.35f) != sample(.85f), "Filter strength did not change pixels");
    }
    ImageFilter(FilterKind::Grayscale, 1)(square);
    ImageFilter(FilterKind::Brightness, .15f)(square);
    ImageFilter(FilterKind::Contrast, .12f)(square);
    ImageFilter(FilterKind::Blur, .25f)(square);
    const auto gray = GetImageColor(square.get(), 12, 12);
    check(gray.r == gray.g && gray.g == gray.b && gray.r != color.r, "Stacked filters did not affect pixels");
    ImageStore store(temp.path, root);
    const auto key = store.save(ImageFolder::Posts, square);
    const auto reopened = ImageStore::load(temp.path / "images" / "posts" / key);
    check(reopened.get().width == 24 && GetImageColor(reopened.get(), 12, 12).r == gray.r, "Managed image round trip");
    const auto disk = ImageStore::load(sourcePath);
    check(disk.get().width == 90 && GetImageColor(disk.get(), 80, 20).b > gray.b, "Original disk image changed");
    Workspace app(temp.path / "first");
    app.load(false);
    const auto user = app.users.create(AccountType::Student, "asha", "Asha", "studentpass", "i26-2001");
    ImageStore managed(app.files.directory(), root);
    const auto image = managed.save(ImageFolder::Posts, square);
    PostDraft post; post.type = PostType::Photo; post.images = {image};
    const auto id = app.posts.create(user, post);
    app.posts.erase(user, id, 1);
    app.save();
    const auto managedPath = app.files.directory() / "images" / "posts" / image;
    check(std::filesystem::exists(managedPath), "Undo lost its image");
    app.tick(6); app.save();
    check(!std::filesystem::exists(managedPath), "Unreferenced managed image survived deletion");
}
}

int main(int argc, char** argv) {
    try {
        const std::string suite = argc > 1 ? argv[1] : "account";
        if (suite == "account") accounts();
        else if (suite == "posts") posts();
        else if (suite == "communication") communication();
        else if (suite == "campus") campus();
        else if (suite == "recovery") recovery();
        else if (suite == "image") images();
        else if (suite == "write-restart" && argc == 3) writeRestartFixture(argv[2]);
        else if (suite == "read-restart" && argc == 3) readRestartFixture(argv[2]);
        else throw std::runtime_error("Unknown test suite");
        std::cout << suite << " passed\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
