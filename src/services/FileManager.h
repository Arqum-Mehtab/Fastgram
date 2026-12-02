#pragma once
#include "core/DynamicArray.h"
#include "core/Serializable.h"
#include <iostream>
#include <string>

struct Settings
{
    bool dark=false;
    int width=480;
    int height=820;
    unsigned int usageLimit=0;
    Id nextUser=1;
    Id nextPost=1;
    Id nextComment=1;
    Id nextMessage=1;
    Id nextNotification=1;
    Id nextGroup=1;
};

std::ostream& operator<<(std::ostream& out, const Settings& settings);

class FileManager
{
public:
    typedef void (*RecordDecodeFn)(unsigned char tag, Reader& in, void* context);
    typedef void (*SnapshotPrepareFn)(const FileManager& staging, void* context);

    explicit FileManager(const std::string& directory);
    const std::string& directory() const
    {
        return directory_;
    }
    bool exists(const std::string& name) const;
    void readRecords(const std::string& name, RecordDecodeFn decode, void* context) const;
    void writeRecords(const std::string& name, const DynamicArray<const Serializable*>& records) const;
    Settings readSettings() const;
    void text(const std::string& name, const std::string& content) const;
    std::string readText(const std::string& name) const;
    void appendActivity(const std::string& message) const;
    std::string preserve(const std::string& name) const;
    bool resumeSnapshot() const;
    void writeSnapshot(SnapshotPrepareFn prepare, void* context) const;
private:
    std::string directory_;
};
