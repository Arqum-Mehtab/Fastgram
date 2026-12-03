#include "FileManager.h"
#include "core/Error.h"
#include "core/Reader.h"
#include "core/Time.h"
#include "core/Writer.h"
#include <cstdio>
#include <fstream>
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

static const unsigned int fileLimit=128*1024*1024;
static const unsigned int recordLimit=4*1024*1024;
static const unsigned int countLimit=200000;
static const char* snapshotFiles[10]={
    "config.txt", "users.dat", "users_index.txt", "follows.dat", "groups.dat",
    "posts.dat", "comments.dat", "tags.txt", "messages.dat", "notifications.dat"
};
static const char* stagingName=".fastagram-staging";
static const char* committedName=".fastagram-committed";
static const char* appliedName=".fastagram-applied";

static std::string joinPath(const std::string& a, const std::string& b)
{
    if(a.empty())
    {
        return b;
    }
    char last=a[a.size()-1];
    if(last=='/' || last=='\\')
    {
        return a+b;
    }
    return a+"/"+b;
}

static bool pathExists(const std::string& path)
{
#ifdef _WIN32
    return GetFileAttributesA(path.c_str())!=INVALID_FILE_ATTRIBUTES;
#else
    struct stat st{};
    return stat(path.c_str(), &st)==0;
#endif
}

static void makeDirs(const std::string& path)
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

static void removeSnapshot(const std::string& directory)
{
    for(int i=0;i<10;i++)
    {
        std::string name=snapshotFiles[i];
        std::remove(joinPath(directory, name).c_str());
        std::remove(joinPath(directory, name+".tmp").c_str());
    }
#ifdef _WIN32
    RemoveDirectoryA(directory.c_str());
#else
    rmdir(directory.c_str());
#endif
}

static void replaceFile(const std::string& source, const std::string& target)
{
#ifdef _WIN32
    if(!MoveFileExA(source.c_str(), target.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
    {
        throw DataError("Could not replace "+target+" ("+std::to_string(GetLastError())+")");
    }
#else
    if(std::rename(source.c_str(), target.c_str())!=0)
    {
        throw DataError("Could not replace "+target);
    }
#endif
}

FileManager::FileManager(const std::string& directory) : directory_(directory)
{
    makeDirs(directory_);
}

bool FileManager::exists(const std::string& name) const
{
    return pathExists(joinPath(directory_, name));
}

std::string FileManager::readText(const std::string& name) const
{
    std::string path=joinPath(directory_, name);
    std::ifstream stream(path.c_str(), std::ios::binary | std::ios::ate);
    std::streampos length=stream.tellg();
    if(length<0 || length>static_cast<std::streampos>(fileLimit))
    {
        throw DataError(name+": unavailable or too large");
    }
    std::string data(static_cast<std::size_t>(length), '\0');
    stream.seekg(0);
    if(!data.empty() && !stream.read(&data[0], static_cast<std::streamsize>(data.size())))
    {
        throw DataError(name+": incomplete read");
    }
    return data;
}

void FileManager::text(const std::string& name, const std::string& content) const
{
    std::string target=joinPath(directory_, name);
    std::string temporary=joinPath(directory_, name+".tmp");
    std::ofstream stream(temporary.c_str(), std::ios::binary | std::ios::trunc);
    if(!content.empty())
    {
        stream.write(content.data(), static_cast<std::streamsize>(content.size()));
    }
    stream.close();
    if(!stream)
    {
        throw DataError(name+": could not write temporary file");
    }
    replaceFile(temporary, target);
}

void FileManager::readRecords(const std::string& name, RecordDecodeFn decode, void* context) const
{
    if(!exists(name))
    {
        return;
    }
    try
    {
        std::string bytes=readText(name);
        Reader in(bytes);
        if(in.raw(4)!="FTG1")
        {
            throw DataError("Bad FTG1 header");
        }
        if(in.number()!=1)
        {
            throw DataError("Unsupported FTG1 version");
        }
        unsigned int count=in.count(countLimit);
        for(unsigned int i=0;i<count;i++)
        {
            unsigned char tag=in.byte();
            std::string payload=in.raw(static_cast<int>(in.count(recordLimit)));
            Reader record(payload);
            decode(tag, record, context);
            record.finish();
        }
        in.finish();
    }
    catch(const AppError& error)
    {
        throw DataError(name+": "+error.what());
    }
}

void FileManager::writeRecords(const std::string& name, const DynamicArray<const Serializable*>& records) const
{
    if(static_cast<unsigned int>(records.size())>countLimit)
    {
        throw DataError(name+": too many records");
    }
    Writer file;
    file.raw("FTG1");
    file.number(1);
    file.number(static_cast<unsigned int>(records.size()));
    for(int i=0;i<records.size();i++)
    {
        const Serializable* record=records[i];
        Writer payload;
        record->write(payload);
        if(payload.bytes().size()>recordLimit || file.bytes().size()+payload.bytes().size()+5>fileLimit)
        {
            throw DataError(name+": binary storage limit exceeded");
        }
        file.byte(record->tag());
        file.number(static_cast<unsigned int>(payload.bytes().size()));
        file.raw(payload.bytes());
    }
    text(name, file.bytes());
}

std::ostream& operator<<(std::ostream& out, const Settings& s)
{
    return out<<"theme="<<(s.dark ? "dark" : "light")<<"\n"
        <<"width="<<s.width<<"\nheight="<<s.height<<"\nusage_limit="<<s.usageLimit
        <<"\nnext_user="<<s.nextUser<<"\nnext_post="<<s.nextPost
        <<"\nnext_comment="<<s.nextComment<<"\nnext_message="<<s.nextMessage
        <<"\nnext_notification="<<s.nextNotification<<"\nnext_group="<<s.nextGroup<<"\n";
}

Settings FileManager::readSettings() const
{
    Settings s;
    if(!exists("config.txt"))
    {
        return s;
    }
    std::string content=readText("config.txt");
    std::size_t pos=0;
    while(pos<content.size())
    {
        std::size_t end=content.find('\n', pos);
        if(end==std::string::npos)
        {
            end=content.size();
        }
        std::string line=content.substr(pos, end-pos);
        pos=end+1;
        if(!line.empty() && line.back()=='\r')
        {
            line.pop_back();
        }
        if(line.empty() || line.front()=='#')
        {
            continue;
        }
        std::size_t split=line.find('=');
        if(split==std::string::npos)
        {
            throw DataError("Invalid config.txt setting");
        }
        std::string key=line.substr(0, split);
        std::string value=line.substr(split+1);
        if(key=="theme")
        {
            if(value!="dark" && value!="light")
            {
                throw DataError("Invalid theme in config.txt");
            }
            s.dark=(value=="dark");
            continue;
        }
        if(value.empty() || value.find_first_not_of("0123456789")!=std::string::npos)
        {
            throw DataError("Invalid number in config.txt");
        }
        unsigned long long number=0;
        for(int i=0;i<static_cast<int>(value.size());i++)
        {
            unsigned long long digit=static_cast<unsigned long long>(value[i]-'0');
            if(number>(0xffffffffull-digit)/10ull)
            {
                throw DataError("Number out of range in config.txt");
            }
            number=number*10ull+digit;
        }
        if(number>=0xffffffffull)
        {
            throw DataError("Number out of range in config.txt");
        }
        unsigned int n=static_cast<unsigned int>(number);
        if(key=="width" && n>=360 && n<=8192)
        {
            s.width=static_cast<int>(n);
        }
        else if(key=="height" && n>=640 && n<=8192)
        {
            s.height=static_cast<int>(n);
        }
        else if(key=="usage_limit")
        {
            s.usageLimit=n;
        }
        else if(key=="next_user" && n!=0)
        {
            s.nextUser=n;
        }
        else if(key=="next_post" && n!=0)
        {
            s.nextPost=n;
        }
        else if(key=="next_comment" && n!=0)
        {
            s.nextComment=n;
        }
        else if(key=="next_message" && n!=0)
        {
            s.nextMessage=n;
        }
        else if(key=="next_notification" && n!=0)
        {
            s.nextNotification=n;
        }
        else if(key=="next_group" && n!=0)
        {
            s.nextGroup=n;
        }
        else
        {
            throw DataError("Unknown or invalid setting: "+key);
        }
    }
    return s;
}

void FileManager::appendActivity(const std::string& message) const
{
    std::ofstream out(joinPath(directory_, "activity.log").c_str(), std::ios::app);
    out<<Time::now().dateTime()<<' '<<message<<"\n";
    out.close();
    if(!out)
    {
        throw DataError("Could not append activity.log");
    }
}

std::string FileManager::preserve(const std::string& name) const
{
    for(int attempt=1;attempt<=1000;attempt++)
    {
        std::string copy=name+".damaged-"+std::to_string(attempt);
        if(exists(copy))
        {
            continue;
        }
        std::string src=joinPath(directory_, name);
        std::string dst=joinPath(directory_, copy);
        std::ifstream in(src.c_str(), std::ios::binary);
        std::ofstream out(dst.c_str(), std::ios::binary | std::ios::trunc);
        if(!in || !out)
        {
            throw DataError("Could not preserve damaged file "+name);
        }
        out<<in.rdbuf();
        out.close();
        if(!out)
        {
            throw DataError("Could not preserve damaged file "+name);
        }
        return copy;
    }
    throw DataError("Could not find an unused recovery file name for "+name);
}

bool FileManager::resumeSnapshot() const
{
    std::string pending=joinPath(directory_, committedName);
    if(!pathExists(pending))
    {
        return false;
    }
    FileManager snapshot(pending);
    for(int i=0;i<10;i++)
    {
        if(!snapshot.exists(snapshotFiles[i]))
        {
            throw DataError(std::string("Committed save is missing ")+snapshotFiles[i]);
        }
    }
    for(int i=0;i<10;i++)
    {
        text(snapshotFiles[i], snapshot.readText(snapshotFiles[i]));
    }
    std::string applied=joinPath(directory_, appliedName);
    removeSnapshot(applied);
    replaceFile(pending, applied);
    removeSnapshot(applied);
    return true;
}

void FileManager::writeSnapshot(SnapshotPrepareFn prepare, void* context) const
{
    resumeSnapshot();
    std::string path=joinPath(directory_, stagingName);
    removeSnapshot(path);
    FileManager staging(path);
    prepare(staging, context);
    for(int i=0;i<10;i++)
    {
        if(!staging.exists(snapshotFiles[i]))
        {
            throw DataError(std::string("Incomplete staged save: ")+snapshotFiles[i]);
        }
    }
    replaceFile(path, joinPath(directory_, committedName));
    resumeSnapshot();
}
