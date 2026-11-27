#include "Account.h"
#include "core/Error.h"
#include "core/Reader.h"
#include "core/RollNumber.h"
#include "core/TextParser.h"
#include "core/Writer.h"
#include <algorithm>
#include <random>

namespace ftg {
namespace {
std::uint64_t demoHash(std::string_view password, std::uint64_t salt) {
    auto hash = 14695981039346656037ull ^ salt;
    for (unsigned round = 0; round < 2048; ++round) {
        for (unsigned char c : password) hash = (hash ^ c) * 1099511628211ull;
        hash = (hash ^ (salt >> (round % 64))) * 1099511628211ull;
    }
    return hash;
}
bool useful(std::string_view value) {
    return value.find_first_not_of(" \t\r\n") != std::string_view::npos;
}
}
bool Account::canDeletePost(Id owner) const { return id_ == owner; }
void Account::setUsername(std::string_view username) {
    const auto normalized = lower(username);
    if (normalized.size() < 3 || normalized.size() > 24 ||
        normalized.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789_.") != std::string::npos)
        throw RuleError("Username must be 3-24 letters, digits, dots or underscores.");
    username_ = normalized;
}
void Account::setRoll(std::string_view roll) {
    roll_ = type() == AccountType::Student ? RollNumber(roll).value() : std::string{};
}
void Account::initialize(Id id, std::string_view username, std::string_view display, std::string_view password, std::string_view roll) {
    if (!id) throw RuleError("An account requires an ID.");
    const auto length = textLength(password);
    if (length < 8 || length > 128 || !useful(password))
        throw RuleError("Use a password with 8-128 characters.");
    setUsername(username);
    setRoll(roll);
    edit(display, {}, {});
    std::random_device random;
    salt_ = (static_cast<std::uint64_t>(random()) << 32) | random();
    hash_ = demoHash(password, salt_);
    id_ = id;
}
void Account::edit(std::string_view display, std::string_view bio, std::string_view avatar) {
    if (textLength(display) > 48 || !useful(display) || display.find_first_of("\r\n\t") != std::string_view::npos)
        throw RuleError("Use a display name with 1-48 characters on one line.");
    if (textLength(bio) > 240) throw RuleError("Bio is limited to 240 characters.");
    if (avatar.size() > 160 || avatar.find_first_of("/\\:") != std::string_view::npos || avatar == "..")
        throw RuleError("Invalid managed avatar name.");
    display_ = display;
    bio_ = bio;
    avatar_ = avatar;
}
bool Account::authenticates(std::string_view password) const {
    return allowsPasswordLogin() && password.size() <= 512 && demoHash(password, salt_) == hash_;
}
void Account::write(Writer& out) const {
    out.number(id_); out.wide(salt_); out.wide(hash_); out.flag(private_);
    out.text(username_); out.text(display_); out.text(roll_); out.text(bio_); out.text(avatar_);
}
void Account::read(Reader& in) {
    id_ = in.number(); salt_ = in.wide(); hash_ = in.wide(); private_ = in.flag();
    if (!id_) throw DataError("Account ID cannot be zero");
    setUsername(in.text(24));
    const auto display = in.text(48 * 4);
    setRoll(in.text(8));
    const auto bio = in.text(240 * 4);
    const auto avatar = in.text(160);
    edit(display, bio, avatar);
}
}
