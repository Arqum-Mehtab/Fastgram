#include "Account.h"
#include "core/Error.h"
#include "core/Reader.h"
#include "core/RollNumber.h"
#include "core/TextParser.h"
#include "core/Writer.h"
#include <cstddef>
#include <cstdint>
#include <ctime>
#include <string>

using namespace std;

uint64_t computeSaltedHash(const string& passwordText, uint64_t saltValue) {
    uint64_t rollingHash = 14695981039346656037ull ^ saltValue;
    for (unsigned roundIndex = 0; roundIndex < 2048; ++roundIndex) {
        for (unsigned char characterByte : passwordText) {
            rollingHash = (rollingHash ^ characterByte) * 1099511628211ull;
        }
        rollingHash = (rollingHash ^ (saltValue >> (roundIndex % 64))) * 1099511628211ull;
    }
    return rollingHash;
}

uint64_t generateSalt() {
    static uint64_t counter = 0;
    uint64_t seed = static_cast<uint64_t>(time(nullptr));
    seed ^= static_cast<uint64_t>(clock()) << 21;
    seed ^= reinterpret_cast<uintptr_t>(&seed);
    seed += (++counter) * 0x9e3779b97f4a7c15ull;
    seed = (seed ^ (seed >> 30)) * 0xbf58476d1ce4e5b9ull;
    seed = (seed ^ (seed >> 27)) * 0x94d049bb133111ebull;
    return seed ^ (seed >> 31);
}

bool hasVisibleCharacters(const string& textValue) {
    return textValue.find_first_not_of(" \t\r\n") != string::npos;
}

bool Account::canDeletePost(Id postOwnerId) const {
    return id_ == postOwnerId;
}

void Account::setUsername(const string& usernameInput) {
    const string normalizedName = lower(usernameInput);
    if (normalizedName.size() < 3 || normalizedName.size() > 24 ||
        normalizedName.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789_.") != string::npos) {
        throw RuleError("Username must be 3-24 letters, digits, dots or underscores.");
    }
    username_ = normalizedName;
}

void Account::setRoll(const string& rollInput) {
    roll_ = type() == AccountType::Student ? RollNumber(rollInput).value() : string{};
}

void Account::initialize(
    Id newAccountId,
    const string& usernameInput,
    const string& displayInput,
    const string& passwordInput,
    const string& rollInput
) {
    if (!newAccountId) {
        throw RuleError("An account requires an ID.");
    }
    const size_t passwordLength = textLength(passwordInput);
    if (passwordLength < 8 || passwordLength > 128 || !hasVisibleCharacters(passwordInput)) {
        throw RuleError("Use a password with 8-128 characters.");
    }
    setUsername(usernameInput);
    setRoll(rollInput);
    edit(displayInput, {}, {});
    salt_ = generateSalt();
    hash_ = computeSaltedHash(passwordInput, salt_);
    id_ = newAccountId;
}

void Account::edit(const string& displayInput, const string& bioInput, const string& avatarInput) {
    if (textLength(displayInput) > 48 || !hasVisibleCharacters(displayInput) ||
        displayInput.find_first_of("\r\n\t") != string::npos) {
        throw RuleError("Use a display name with 1-48 characters on one line.");
    }   
    if (textLength(bioInput) > 240) {
        throw RuleError("Bio is limited to 240 characters.");
    }
    if (avatarInput.size() > 160 || avatarInput.find_first_of("/\\:") != string::npos || avatarInput == "..") {
        throw RuleError("Invalid managed avatar name.");
    }
    display_ = displayInput;
    bio_ = bioInput;
    avatar_ = avatarInput;
}

bool Account::authenticates(const string& passwordInput) const {
    return allowsPasswordLogin() && passwordInput.size() <= 512 &&
        computeSaltedHash(passwordInput, salt_) == hash_;
}

void Account::write(Writer& outputWriter) const {
    outputWriter.number(id_);
    outputWriter.wide(salt_);
    outputWriter.wide(hash_);
    outputWriter.flag(private_);
    outputWriter.text(username_);
    outputWriter.text(display_);
    outputWriter.text(roll_);
    outputWriter.text(bio_);
    outputWriter.text(avatar_);
}

void Account::read(Reader& inputReader) {
    id_ = inputReader.number();
    salt_ = inputReader.wide();
    hash_ = inputReader.wide();
    private_ = inputReader.flag();
    if (!id_) {
        throw DataError("Account ID cannot be zero");
    }
    setUsername(inputReader.text(24));
    const string loadedDisplayName = inputReader.text(48 * 4);
    setRoll(inputReader.text(8));
    const string loadedBio = inputReader.text(240 * 4);
    const string loadedAvatar = inputReader.text(160);
    edit(loadedDisplayName, loadedBio, loadedAvatar);
}