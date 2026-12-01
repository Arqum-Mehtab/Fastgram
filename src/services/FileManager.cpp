#include "FileManager.h"
#include "core/Error.h"
#include "core/Reader.h"
#include "core/Time.h"
#include "core/Writer.h"
#include <cstddef>
#include <fstream>
#include <ostream>
#include <string>
#include <string_view>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#else
#include <sys/stat.h>
#include <unistd.h>
#endif

using namespace std;

    const uint32_t fileLimit = 128 * 1024 * 1024;
    const uint32_t recordLimit = 4 * 1024 * 1024;
    const uint32_t countLimit = 200000;
    const char* const snapshotFiles[] = {
        "config.txt", "users.dat", "users_index.txt", "follows.dat", "groups.dat",
        "posts.dat", "comments.dat", "tags.txt", "messages.dat", "notifications.dat"
    };
    const auto stagingName = ".fastagram-staging";
    const auto committedName = ".fastagram-committed";
    const auto appliedName = ".fastagram-applied";

    string joinPath(const string& base, const string& name) {
        if (base.empty()) return name;
        if (base.back() == '/' || base.back() == '\\') return base + name;
        return base + '/' + name;
    }

    string fileNameOnly(const string& path) {
        const size_t pos = path.find_last_of("/\\");
        return pos == string::npos ? path : path.substr(pos + 1);
    }

    bool pathExists(const string& path) {
#ifdef _WIN32
        return GetFileAttributesA(path.c_str()) != INVALID_FILE_ATTRIBUTES;
#else
        struct stat info {};
        return stat(path.c_str(), &info) == 0;
#endif
    }

    void ensureDirectories(const string& directory) {
        if (directory.empty()) return;
        for (size_t i = 1; i <= directory.size(); ++i) {
            if (i == directory.size() || directory[i] == '/' || directory[i] == '\\') {
                if (i == 2 && directory[1] == ':') continue;
                const string sub = directory.substr(0, i);
#ifdef _WIN32
                CreateDirectoryA(sub.c_str(), nullptr);
#else
                mkdir(sub.c_str(), 0755);
#endif
            }
        }
    }

    void removeDirectoryOnly(const string& directory) {
#ifdef _WIN32
        RemoveDirectoryA(directory.c_str());
#else
        rmdir(directory.c_str());
#endif
    }

    void removeSnapshot(const string& directory) {
        for (const char* name : snapshotFiles) {
            const string filePath = joinPath(directory, name);
            remove(filePath.c_str());
            remove((filePath + ".tmp").c_str());
        }
        removeDirectoryOnly(directory);
    }

    void replace(const string& source, const string& target) {
#ifdef _WIN32
        if (!MoveFileExA(source.c_str(), target.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
            throw DataError("Could not replace " + fileNameOnly(target) + " (" + to_string(GetLastError()) + ")");
#else
        if (rename(source.c_str(), target.c_str()) != 0)
            throw DataError("Could not replace " + fileNameOnly(target));
#endif
    }


FileManager::FileManager(const string& directory) : directory_(directory) {
    ensureDirectories(directory_);
}

bool FileManager::exists(const string& name) const {
    return pathExists(joinPath(directory_, name));
}

string FileManager::readText(const string& name) const {
    const string path = joinPath(directory_, name);
    ifstream stream(path, ios::binary | ios::ate);
    const auto length = stream.tellg();
    if (length < 0 || length > fileLimit) throw DataError(name + ": unavailable or too large");
    string data(static_cast<size_t>(length), '\0');
    stream.seekg(0);
    if (!stream.read(data.data(), static_cast<streamsize>(data.size()))) throw DataError(name + ": incomplete read");
    return data;
}

void FileManager::text(const string& name, string_view content) const {
    const string target = joinPath(directory_, name);
    const string temporary = joinPath(directory_, name + ".tmp");
    ofstream stream(temporary, ios::binary | ios::trunc);
    stream.write(content.data(), static_cast<streamsize>(content.size()));
    stream.close();
    if (!stream) throw DataError(name + ": could not write temporary file");
    replace(temporary, target);
}

void FileManager::readRecords(const string& name, const Decode& decode) const {
    if (!exists(name)) return;
    try {
        const string bytes = readText(name);
        Reader in(bytes);
        if (in.raw(4) != "FTG1") throw DataError("Bad FTG1 header");
        if (in.number() != 1) throw DataError("Unsupported FTG1 version");
        const uint32_t count = in.count(countLimit);
        for (uint32_t i = 0; i < count; ++i) {
            const uint8_t tag = in.byte();
            Reader record(in.raw(in.count(recordLimit)));
            decode(tag, record);
            record.finish();
        }
        in.finish();
    }
    catch (const exception& error) {
        throw DataError(name + ": " + error.what());
    }
}

void FileManager::writeRecords(const string& name, const Serializable* const* records, size_t recordCount) const {
    if (recordCount > countLimit) throw DataError(name + ": too many records");
    Writer file;
    file.raw("FTG1");
    file.number(1);
    file.number(static_cast<uint32_t>(recordCount));
    for (size_t i = 0; i < recordCount; ++i) {
        const Serializable* record = records[i];
        Writer payload;
        record->write(payload);
        if (payload.bytes().size() > recordLimit || file.bytes().size() + payload.bytes().size() + 5 > fileLimit)
            throw DataError(name + ": binary storage limit exceeded");
        file.byte(record->tag());
        file.number(static_cast<uint32_t>(payload.bytes().size()));
        file.raw(payload.bytes());
    }
    text(name, file.bytes());
}

ostream& operator<<(ostream& out, const Settings& s) {
    return out << "theme=" << (s.dark ? "dark" : "light") << '\n'
        << "width=" << s.width << "\nheight=" << s.height << "\nusage_limit=" << s.usageLimit
        << "\nnext_user=" << s.nextUser << "\nnext_post=" << s.nextPost
        << "\nnext_comment=" << s.nextComment << "\nnext_message=" << s.nextMessage
        << "\nnext_notification=" << s.nextNotification << "\nnext_group=" << s.nextGroup << '\n';
}

Settings FileManager::readSettings() const {
    Settings s;
    if (!exists("config.txt")) return s;
    const string content = readText("config.txt");
    size_t lineStart = 0;
    while (lineStart < content.size()) {
        const size_t lineEnd = content.find('\n', lineStart);
        string line = lineEnd == string::npos
            ? content.substr(lineStart)
            : content.substr(lineStart, lineEnd - lineStart);
        lineStart = lineEnd == string::npos ? content.size() : lineEnd + 1;

        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty() || line.front() == '#') continue;
        const size_t split = line.find('=');
        if (split == string::npos) throw DataError("Invalid config.txt setting");
        const string key = line.substr(0, split);
        const string value = line.substr(split + 1);
        if (key == "theme") {
            if (value != "dark" && value != "light") throw DataError("Invalid theme in config.txt");
            s.dark = value == "dark";
            continue;
        }
        if (value.empty() || value.find_first_not_of("0123456789") != string::npos)
            throw DataError("Invalid number in config.txt");
        unsigned long long number;
        try { number = stoull(value); }
        catch (const exception&) { throw DataError("Number out of range in config.txt"); }
        if (number >= UINT32_MAX) throw DataError("Number out of range in config.txt");
        const uint32_t n = static_cast<uint32_t>(number);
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

void FileManager::appendActivity(string_view message) const {
    ofstream out(joinPath(directory_, "activity.log"), ios::app);
    out << Time::now().dateTime() << ' ' << message << '\n';
    out.close();
    if (!out) throw DataError("Could not append activity.log");
}

string FileManager::preserve(const string& name) const {
    for (int attempt = 1; attempt <= 1000; ++attempt) {
        const string copy = name + ".damaged-" + to_string(attempt);
        const string targetPath = joinPath(directory_, copy);
        if (pathExists(targetPath)) continue;

        ifstream sourceStream(joinPath(directory_, name), ios::binary);
        ofstream targetStream(targetPath, ios::binary | ios::trunc);
        if (!sourceStream || !targetStream) {
            throw DataError("Could not copy recovery file for " + name);
        }
        targetStream << sourceStream.rdbuf();
        targetStream.close();
        if (!targetStream) {
            throw DataError("Could not finish writing recovery file for " + name);
        }
        return copy;
    }
    throw DataError("Could not find an unused recovery file name for " + name);
}

bool FileManager::resumeSnapshot() const {
    const string pending = joinPath(directory_, committedName);
    if (!pathExists(pending)) return false;
    const FileManager snapshot(pending);
    for (const char* name : snapshotFiles) {
        if (!snapshot.exists(name)) throw DataError(string("Committed save is missing ") + name);
    }
    for (const char* name : snapshotFiles) text(name, snapshot.readText(name));
    const string applied = joinPath(directory_, appliedName);
    removeSnapshot(applied);
    replace(pending, applied);
    removeSnapshot(applied);
    return true;
}

void FileManager::writeSnapshot(const SnapshotTask& prepare) const {
    resumeSnapshot();
    const string path = joinPath(directory_, stagingName);
    removeSnapshot(path);
    const FileManager staging(path);
    prepare(staging);
    for (const char* name : snapshotFiles) {
        if (!staging.exists(name)) throw DataError(string("Incomplete staged save: ") + name);
    }
    replace(path, joinPath(directory_, committedName));
    resumeSnapshot();
}