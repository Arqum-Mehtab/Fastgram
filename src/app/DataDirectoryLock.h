#pragma once
#include <string>

class DataDirectoryLock
{
public:
    explicit DataDirectoryLock(const std::string& directory);
    ~DataDirectoryLock();
    DataDirectoryLock(const DataDirectoryLock&)=delete;
    DataDirectoryLock& operator=(const DataDirectoryLock&)=delete;
private:
#ifdef _WIN32
    void* handle_=nullptr;
#else
    int descriptor_=-1;
#endif
};
