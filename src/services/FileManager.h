#pragma once
#include "core/Serializable.h"
#include <cstddef>
#include <cstdint>
#include <fstream>
#include <string>
#include <string_view>

using namespace std;

struct Settings {
    bool dark = false;
    int width = 480, height = 820;
    uint32_t usageLimit = 0;
    Id nextUser = 1, nextPost = 1, nextComment = 1, nextMessage = 1, nextNotification = 1, nextGroup = 1;
};
ostream& operator<<(ostream& out, const Settings& settings);

class FileManager {
public:
    class Decode {
    public:
        Decode() = default;
        Decode(nullptr_t) noexcept {}

        template <typename Callable>
        Decode(Callable callable)
            : target(new Model<Callable>(callable)) {
        }

        Decode(const Decode& other)
            : target(other.target ? other.target->clone() : nullptr) {
        }

        Decode(Decode& other)
            : Decode(static_cast<const Decode&>(other)) {
        }

        Decode& operator=(const Decode& other) {
            if (this != &other) {
                Concept* copied = other.target ? other.target->clone() : nullptr;
                delete target;
                target = copied;
            }
            return *this;
        }

        Decode(Decode&& other) noexcept : target(other.target) {
            other.target = nullptr;
        }

        Decode& operator=(Decode&& other) noexcept {
            if (this != &other) {
                delete target;
                target = other.target;
                other.target = nullptr;
            }
            return *this;
        }

        ~Decode() {
            delete target;
        }

        explicit operator bool() const noexcept {
            return target != nullptr;
        }

        void operator()(uint8_t tag, Reader& reader) const {
            if (target) {
                target->invoke(tag, reader);
            }
        }

    private:
        struct Concept {
            virtual ~Concept() = default;
            virtual void invoke(uint8_t tag, Reader& reader) const = 0;
            virtual Concept* clone() const = 0;
        };

        template <typename Callable>
        struct Model final : Concept {
            Callable fn;

            explicit Model(Callable f) : fn(f) {}

            void invoke(uint8_t tag, Reader& reader) const override {
                fn(tag, reader);
            }

            Concept* clone() const override {
                return new Model<Callable>(fn);
            }
        };

        Concept* target = nullptr;
    };

    class SnapshotTask {
    public:
        SnapshotTask() = default;
        SnapshotTask(nullptr_t) noexcept {}

        template <typename Callable>
        SnapshotTask(Callable callable)
            : target(new Model<Callable>(callable)) {
        }

        SnapshotTask(const SnapshotTask& other)
            : target(other.target ? other.target->clone() : nullptr) {
        }

        SnapshotTask(SnapshotTask& other)
            : SnapshotTask(static_cast<const SnapshotTask&>(other)) {
        }

        SnapshotTask& operator=(const SnapshotTask& other) {
            if (this != &other) {
                Concept* copied = other.target ? other.target->clone() : nullptr;
                delete target;
                target = copied;
            }
            return *this;
        }

        SnapshotTask(SnapshotTask&& other) noexcept : target(other.target) {
            other.target = nullptr;
        }

        SnapshotTask& operator=(SnapshotTask&& other) noexcept {
            if (this != &other) {
                delete target;
                target = other.target;
                other.target = nullptr;
            }
            return *this;
        }

        ~SnapshotTask() {
            delete target;
        }

        explicit operator bool() const noexcept {
            return target != nullptr;
        }

        void operator()(const FileManager& manager) const {
            if (target) {
                target->invoke(manager);
            }
        }

    private:
        struct Concept {
            virtual ~Concept() = default;
            virtual void invoke(const FileManager& manager) const = 0;
            virtual Concept* clone() const = 0;
        };

        template <typename Callable>
        struct Model final : Concept {
            Callable fn;

            explicit Model(Callable f) : fn(f) {}

            void invoke(const FileManager& manager) const override {
                fn(manager);
            }

            Concept* clone() const override {
                return new Model<Callable>(fn);
            }
        };

        Concept* target = nullptr;
    };

    explicit FileManager(const string& directory);
    const string& directory() const { return directory_; }
    bool exists(const string& name) const;
    void readRecords(const string& name, const Decode& decode) const;
    void writeRecords(const string& name, const Serializable* const* records, size_t recordCount) const;
    Settings readSettings() const;
    void text(const string& name, string_view content) const;
    string readText(const string& name) const;
    void appendActivity(string_view message) const;
    string preserve(const string& name) const;
    bool resumeSnapshot() const;
    void writeSnapshot(const SnapshotTask& prepare) const;

private:
    string directory_;
};