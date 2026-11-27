#pragma once
#include "core/Serializable.h"
#include <filesystem>
#include <functional>
#include <string>
#include <vector>

namespace ftg {
struct Settings {
    bool dark = false;
    int width = 480, height = 820;
    std::uint32_t usageLimit = 0;
    Id nextUser = 1, nextPost = 1, nextComment = 1, nextMessage = 1, nextNotification = 1, nextGroup = 1;
};
std::ostream& operator<<(std::ostream& out, const Settings& settings);

class FileManager {
public:
    using Decode = std::function<void(std::uint8_t, Reader&)>;
    explicit FileManager(std::filesystem::path directory);
    const std::filesystem::path& directory() const { return directory_; }
    bool exists(const std::string& name) const;
    void readRecords(const std::string& name, const Decode& decode) const;
    void writeRecords(const std::string& name, const std::vector<const Serializable*>& records) const;
    Settings readSettings() const;
    void text(const std::string& name, std::string_view content) const;
    std::string readText(const std::string& name) const;
    void appendActivity(std::string_view message) const;
    std::string preserve(const std::string& name) const;
    bool resumeSnapshot() const;
    void writeSnapshot(const std::function<void(const FileManager&)>& prepare) const;
private:
    std::filesystem::path directory_;
};
}
