#include "FileManager.h"
#include "core/Error.h"
#include "core/Reader.h"
#include "core/Time.h"
#include "core/Writer.h"
#include <fstream>
#include <array>
#include <sstream>
#include <system_error>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

namespace ftg {
namespace fs = std::filesystem;
namespace {
constexpr std::uint32_t fileLimit = 128 * 1024 * 1024;
constexpr std::uint32_t recordLimit = 4 * 1024 * 1024;
constexpr std::uint32_t countLimit = 200000;
constexpr std::array snapshotFiles{"config.txt", "users.dat", "users_index.txt", "follows.dat", "groups.dat",
    "posts.dat", "comments.dat", "tags.txt", "messages.dat", "notifications.dat"};
constexpr auto stagingName = ".fastagram-staging";
constexpr auto committedName = ".fastagram-committed";
constexpr auto appliedName = ".fastagram-applied";
void removeSnapshot(const fs::path& directory) {
    std::error_code ignored;
    for (const auto* name : snapshotFiles) {
        fs::remove(directory / name, ignored);
        fs::remove(directory / (std::string(name) + ".tmp"), ignored);
    }
    fs::remove(directory, ignored);
}
void replace(const fs::path& source, const fs::path& target) {
#ifdef _WIN32
    if (!MoveFileExW(source.c_str(), target.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
        throw DataError("Could not replace " + target.filename().string() + " (" + std::to_string(GetLastError()) + ")");
#else
    fs::rename(source, target);
#endif
}
}

FileManager::FileManager(fs::path directory) : directory_(std::move(directory)) { fs::create_directories(directory_); }
bool FileManager::exists(const std::string& name) const { return fs::exists(directory_ / name); }

std::string FileManager::readText(const std::string& name) const {
    const auto path = directory_ / name;
    std::ifstream stream(path, std::ios::binary | std::ios::ate);
    const auto length = stream.tellg();
    if (length < 0 || length > fileLimit) throw DataError(name + ": unavailable or too large");
    std::string data(static_cast<std::size_t>(length), '\0');
    stream.seekg(0);
    if (!stream.read(data.data(), static_cast<std::streamsize>(data.size()))) throw DataError(name + ": incomplete read");
    return data;
}
void FileManager::text(const std::string& name, std::string_view content) const {
    const auto target = directory_ / name;
    const auto temporary = directory_ / (name + ".tmp");
    std::ofstream stream(temporary, std::ios::binary | std::ios::trunc);
    stream.write(content.data(), static_cast<std::streamsize>(content.size()));
    stream.close();
    if (!stream) throw DataError(name + ": could not write temporary file");
    replace(temporary, target);
}
void FileManager::readRecords(const std::string& name, const Decode& decode) const {
    if (!exists(name)) return;
    try {
        const auto bytes = readText(name);
        Reader in(bytes);
        if (in.raw(4) != "FTG1") throw DataError("Bad FTG1 header");
        if (in.number() != 1) throw DataError("Unsupported FTG1 version");
        const auto count = in.count(countLimit);
        for (std::uint32_t i = 0; i < count; ++i) {
            const auto tag = in.byte();
            Reader record(in.raw(in.count(recordLimit)));
            decode(tag, record);
            record.finish();
        }
        in.finish();
    } catch (const std::exception& error) {
        throw DataError(name + ": " + error.what());
    }
}
void FileManager::writeRecords(const std::string& name, const std::vector<const Serializable*>& records) const {
    if (records.size() > countLimit) throw DataError(name + ": too many records");
    Writer file;
    file.raw("FTG1");
    file.number(1);
    file.number(static_cast<std::uint32_t>(records.size()));
    for (const auto* record : records) {
        Writer payload;
        record->write(payload);
        if (payload.bytes().size() > recordLimit || file.bytes().size() + payload.bytes().size() + 5 > fileLimit)
            throw DataError(name + ": binary storage limit exceeded");
        file.byte(record->tag());
        file.number(static_cast<std::uint32_t>(payload.bytes().size()));
        file.raw(payload.bytes());
    }
    text(name, file.bytes());
}

std::ostream& operator<<(std::ostream& out, const Settings& s) {
    return out << "theme=" << (s.dark ? "dark" : "light") << '\n'
        << "width=" << s.width << "\nheight=" << s.height << "\nusage_limit=" << s.usageLimit
        << "\nnext_user=" << s.nextUser << "\nnext_post=" << s.nextPost
        << "\nnext_comment=" << s.nextComment << "\nnext_message=" << s.nextMessage
        << "\nnext_notification=" << s.nextNotification << "\nnext_group=" << s.nextGroup << '\n';
}
Settings FileManager::readSettings() const {
    Settings s;
    if (!exists("config.txt")) return s;
    std::istringstream input(readText("config.txt"));
    std::string line;
    while (std::getline(input, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty() || line.front() == '#') continue;
        const auto split = line.find('=');
        if (split == std::string::npos) throw DataError("Invalid config.txt setting");
        const auto key = line.substr(0, split);
        const auto value = line.substr(split + 1);
        if (key == "theme") {
            if (value != "dark" && value != "light") throw DataError("Invalid theme in config.txt");
            s.dark = value == "dark";
            continue;
        }
        if (value.empty() || value.find_first_not_of("0123456789") != std::string::npos)
            throw DataError("Invalid number in config.txt");
        unsigned long long number;
        try { number = std::stoull(value); }
        catch (const std::exception&) { throw DataError("Number out of range in config.txt"); }
        if (number >= UINT32_MAX) throw DataError("Number out of range in config.txt");
        const auto n = static_cast<std::uint32_t>(number);
        if (key == "width" && n >= 360 && n <= 8192) s.width = static_cast<int>(n);
        else if (key == "height" && n >= 640 && n <= 8192) s.height = static_cast<int>(n);
        else if (key == "usage_limit") s.usageLimit = n;
        else if (key == "next_user" && n) s.nextUser = n;
        else if (key == "next_post" && n) s.nextPost = n;
        else if (key == "next_comment" && n) s.nextComment = n;
        else if (key == "next_message" && n) s.nextMessage = n;
        else if (key == "next_notification" && n) s.nextNotification = n;
        else if (key == "next_group" && n) s.nextGroup = n;
        else throw DataError("Unknown or invalid setting: " + key);
    }
    return s;
}
void FileManager::appendActivity(std::string_view message) const {
    std::ofstream out(directory_ / "activity.log", std::ios::app);
    out << Time::now().dateTime() << ' ' << message << '\n';
    out.close();
    if (!out) throw DataError("Could not append activity.log");
}
std::string FileManager::preserve(const std::string& name) const {
    for (int attempt = 1; attempt <= 1000; ++attempt) {
        const auto copy = name + ".damaged-" + std::to_string(attempt);
        if (fs::exists(directory_ / copy)) continue;
        fs::copy_file(directory_ / name, directory_ / copy);
        return copy;
    }
    throw DataError("Could not find an unused recovery file name for " + name);
}
bool FileManager::resumeSnapshot() const {
    const auto pending = directory_ / committedName;
    if (!fs::exists(pending)) return false;
    const FileManager snapshot(pending);
    for (const auto* name : snapshotFiles) {
        if (!snapshot.exists(name)) throw DataError(std::string("Committed save is missing ") + name);
    }
    for (const auto* name : snapshotFiles) text(name, snapshot.readText(name));
    const auto applied = directory_ / appliedName;
    removeSnapshot(applied);
    fs::rename(pending, applied);
    removeSnapshot(applied);
    return true;
}
void FileManager::writeSnapshot(const std::function<void(const FileManager&)>& prepare) const {
    resumeSnapshot();
    const auto path = directory_ / stagingName;
    removeSnapshot(path);
    const FileManager staging(path);
    prepare(staging);
    for (const auto* name : snapshotFiles) {
        if (!staging.exists(name)) throw DataError(std::string("Incomplete staged save: ") + name);
    }
    fs::rename(path, directory_ / committedName);
    resumeSnapshot();
}
}
