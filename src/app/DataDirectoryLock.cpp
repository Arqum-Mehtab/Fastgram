#include "DataDirectoryLock.h"
#include "core/Error.h"
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#else
#include <fcntl.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

static void makeLockDirs(const std::string& path)
{
    std::string current="";
    for(int i=0;i<static_cast<int>(path.size());i++)
    {
        char c=path[i];
        current+=c;
        if((c=='/' || c=='\\') && current.size()>1)
        {
            if(current.size()==3 && current[1]==':')
            {
                continue;
            }
#ifdef _WIN32
            CreateDirectoryA(current.c_str(), nullptr);
#else
            mkdir(current.c_str(), 0755);
#endif
        }
    }
    if(!current.empty())
    {
#ifdef _WIN32
        CreateDirectoryA(current.c_str(), nullptr);
#else
        mkdir(current.c_str(), 0755);
#endif
    }
}

DataDirectoryLock::DataDirectoryLock(const std::string& directory)
{
    makeLockDirs(directory);
    std::string sep=(!directory.empty() && (directory.back()=='/' || directory.back()=='\\')) ? "" : "/";
    std::string path=directory+sep+"workspace.lock";
#ifdef _WIN32
    handle_=CreateFileA(path.c_str(), GENERIC_READ | GENERIC_WRITE, 0, nullptr, OPEN_ALWAYS,
                          FILE_ATTRIBUTE_NORMAL, nullptr);
    if(handle_==INVALID_HANDLE_VALUE)
    {
        throw DataError("The data folder is open in another FASTagram instance or cannot be locked.");
    }
#else
    descriptor_=open(path.c_str(), O_CREAT | O_RDWR, 0600);
    if(descriptor_<0 || flock(descriptor_, LOCK_EX | LOCK_NB)!=0)
    {
        if(descriptor_>=0)
        {
            close(descriptor_);
        }
        throw DataError("The data folder is open in another FASTagram instance or cannot be locked.");
    }
#endif
}

DataDirectoryLock::~DataDirectoryLock()
{
#ifdef _WIN32
    CloseHandle(handle_);
#else
    close(descriptor_);
#endif
}
