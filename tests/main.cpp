#include "core/Error.h"
#include "core/RollNumber.h"
#include "core/Session.h"
#include "models/Bot.h"
#include "services/FileManager.h"
#include "services/UserManager.h"
#include <chrono>
#include <filesystem>
#include <iostream>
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
}

int main(int argc, char** argv) {
    try {
        const std::string suite = argc > 1 ? argv[1] : "account";
        if (suite == "account") accounts();
        else throw std::runtime_error("Unknown test suite");
        std::cout << suite << " passed\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
