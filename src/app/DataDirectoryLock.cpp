#include "DataDirectoryLock.h"
#include "core/Error.h"
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#else
#include <fcntl.h>
#include <sys/file.h>
#include <unistd.h>
#endif

namespace ftg {
DataDirectoryLock::DataDirectoryLock(const std::filesystem::path& directory) {
    std::filesystem::create_directories(directory);
    const auto path = directory / "workspace.lock";
#ifdef _WIN32
    handle_ = CreateFileW(path.c_str(), GENERIC_READ | GENERIC_WRITE, 0, nullptr, OPEN_ALWAYS,
                          FILE_ATTRIBUTE_NORMAL, nullptr);
    if (handle_ == INVALID_HANDLE_VALUE)
        throw DataError("The data folder is open in another FASTagram instance or cannot be locked.");
#else
    descriptor_ = open(path.c_str(), O_CREAT | O_RDWR, 0600);
    if (descriptor_ < 0 || flock(descriptor_, LOCK_EX | LOCK_NB) != 0) {
        if (descriptor_ >= 0) close(descriptor_);
        throw DataError("The data folder is open in another FASTagram instance or cannot be locked.");
    }
#endif
}
DataDirectoryLock::~DataDirectoryLock() {
#ifdef _WIN32
    CloseHandle(handle_);
#else
    close(descriptor_);
#endif
}
}
