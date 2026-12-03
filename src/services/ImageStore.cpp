#include "ImageStore.h"
#include "core/Error.h"
#include "core/RollNumber.h"
#include <cstdio>
#include <ctime>
#include <fstream>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef NOGDI
#define NOGDI
#endif
#ifndef NOUSER
#define NOUSER
#endif
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#else
#include <dirent.h>
#include <sys/stat.h>
#endif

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

static std::string fileExtension(const std::string& path)
{
    std::size_t slash=path.find_last_of("/\\");
    std::size_t dot=path.find_last_of('.');
    if(dot==std::string::npos || (slash!=std::string::npos && dot<slash))
    {
        return "";
    }
    return lower(path.substr(dot));
}

static bool accepted(const std::string& path)
{
    std::string ext=fileExtension(path);
    return ext==".png" || ext==".jpg" || ext==".jpeg" || ext==".bmp";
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

static bool isDir(const std::string& path)
{
#ifdef _WIN32
    DWORD attr=GetFileAttributesA(path.c_str());
    return attr!=INVALID_FILE_ATTRIBUTES && (attr & FILE_ATTRIBUTE_DIRECTORY)!=0;
#else
    struct stat st{};
    return stat(path.c_str(), &st)==0 && S_ISDIR(st.st_mode);
#endif
}

static bool isRegular(const std::string& path)
{
#ifdef _WIN32
    DWORD attr=GetFileAttributesA(path.c_str());
    return attr!=INVALID_FILE_ATTRIBUTES && (attr & FILE_ATTRIBUTE_DIRECTORY)==0;
#else
    struct stat st{};
    return stat(path.c_str(), &st)==0 && S_ISREG(st.st_mode);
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

static void listImagesInDir(const std::string& dir, DynamicArray<std::string>& out)
{
    if(!isDir(dir))
    {
        return;
    }
#ifdef _WIN32
    WIN32_FIND_DATAA data{};
    HANDLE handle=FindFirstFileA(joinPath(dir, "*").c_str(), &data);
    if(handle==INVALID_HANDLE_VALUE)
    {
        return;
    }
    do
    {
        if((data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)==0)
        {
            std::string full=joinPath(dir, data.cFileName);
            if(accepted(full))
            {
                out.push_back(full);
            }
        }
    }
    while(FindNextFileA(handle, &data)!=0);
    FindClose(handle);
#else
    DIR* d=opendir(dir.c_str());
    if(d==nullptr)
    {
        return;
    }
    struct dirent* entry=nullptr;
    while((entry=readdir(d))!=nullptr)
    {
        std::string full=joinPath(dir, entry->d_name);
        if(isRegular(full) && accepted(full))
        {
            out.push_back(full);
        }
    }
    closedir(d);
#endif
}

static float clampFloat(float v, float lo, float hi)
{
    if(v<lo)
    {
        return lo;
    }
    if(v>hi)
    {
        return hi;
    }
    return v;
}

ImageStore::ImageStore(const std::string& data, const std::string& resources)
    : data_(data), resources_(resources)
{
}

ImageStore::~ImageStore()
{
    clear();
}

std::string ImageStore::directory(ImageFolder folder) const
{
    std::string root=joinPath(data_, "images");
    switch(folder)
    {
    case ImageFolder::Posts:
        return joinPath(root, "posts");
    case ImageFolder::Avatars:
        return joinPath(root, "avatars");
    case ImageFolder::Messages:
        return joinPath(root, "messages");
    }
    throw RuleError("Unknown image folder.");
}

DynamicArray<std::string> ImageStore::choices() const
{
    DynamicArray<std::string> result;
    listImagesInDir(joinPath(joinPath(resources_, "images"), "art"), result);
    listImagesInDir(joinPath(data_, "import"), result);
    for(int i=0;i<result.size();i++)
    {
        for(int j=i+1;j<result.size();j++)
        {
            if(result[j]<result[i])
            {
                std::string tmp=result[i];
                result[i]=result[j];
                result[j]=tmp;
            }
        }
    }
    return result;
}

OwnedImage ImageStore::load(const std::string& path)
{
    if(!accepted(path))
    {
        throw RuleError("Choose a PNG, JPEG or BMP image.");
    }
    std::ifstream stream(path.c_str(), std::ios::binary | std::ios::ate);
    std::streampos length=stream.tellg();
    if(length<=0 || length>32*1024*1024)
    {
        throw RuleError("The image must be readable and smaller than 32 MB.");
    }
    int byteCount=static_cast<int>(length);
    unsigned char* bytes=new unsigned char[byteCount];
    stream.seekg(0);
    if(!stream.read(reinterpret_cast<char*>(bytes), byteCount))
    {
        delete[] bytes;
        throw RuleError("The image could not be read.");
    }
    std::string ext=fileExtension(path);
    if(ext==".jpeg")
    {
        ext=".jpg";
    }
    OwnedImage image(LoadImageFromMemory(ext.c_str(), bytes, byteCount));
    delete[] bytes;
    if(!image || image.get().width<=0 || image.get().height<=0)
    {
        throw RuleError("Raylib could not decode that image.");
    }
    if(image.get().width>8192 || image.get().height>8192)
    {
        throw RuleError("The image must be at most 8192 pixels on either side.");
    }
    return image;
}

OwnedImage ImageStore::square(const OwnedImage& source, float x, float y, float size, int maxSide)
{
    if(!source || maxSide<=0)
    {
        throw RuleError("Choose an image first.");
    }
    OwnedImage copy=source;
    Image& img=copy.get();
    int minDim=img.width<img.height ? img.width : img.height;
    int side=static_cast<int>(static_cast<float>(minDim)*clampFloat(size, .05f, 1.f));
    if(side<1)
    {
        side=1;
    }
    int left=static_cast<int>(static_cast<float>(img.width-side)*clampFloat(x, 0.f, 1.f));
    int top=static_cast<int>(static_cast<float>(img.height-side)*clampFloat(y, 0.f, 1.f));
    Rectangle cropRect={static_cast<float>(left), static_cast<float>(top), static_cast<float>(side), static_cast<float>(side)};
    ImageCrop(&img, cropRect);
    if(side>maxSide)
    {
        ImageResize(&img, maxSide, maxSide);
    }
    return copy;
}

std::string ImageStore::save(ImageFolder folder, const OwnedImage& data)
{
    if(!data)
    {
        throw RuleError("Choose an image first.");
    }
    std::string dir=directory(folder);
    makeDirs(dir);
    long long tick=static_cast<long long>(std::time(nullptr));
    std::string name="";
    do
    {
        sequence_++;
        name="img-"+std::to_string(tick)+"-"+std::to_string(sequence_)+".png";
    }
    while(pathExists(joinPath(dir, name)));
    int size=0;
    unsigned char* png=ExportImageToMemory(data.get(), ".png", &size);
    if(png==nullptr || size<=0)
    {
        if(png!=nullptr)
        {
            MemFree(png);
        }
        throw DataError("Could not encode the managed image.");
    }
    std::string staging=joinPath(dir, name+".tmp");
    std::ofstream out(staging.c_str(), std::ios::binary);
    out.write(reinterpret_cast<const char*>(png), size);
    out.close();
    MemFree(png);
    if(!out)
    {
        throw DataError("Could not write the managed image.");
    }
    std::string target=joinPath(dir, name);
#ifdef _WIN32
    if(!MoveFileExA(staging.c_str(), target.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
    {
        throw DataError("Could not rename the managed image.");
    }
#else
    if(std::rename(staging.c_str(), target.c_str())!=0)
    {
        throw DataError("Could not rename the managed image.");
    }
#endif
    return name;
}

bool ImageStore::draw(ImageFolder folder, const std::string& key, Rectangle area)
{
    if(key.empty() || key.find_first_of("/\\:")!=std::string::npos || key=="..")
    {
        return false;
    }
    std::string path=joinPath(directory(folder), key);
    int foundIndex=-1;
    for(int i=0;i<textures_.size();i++)
    {
        if(textures_[i].path==path)
        {
            foundIndex=i;
            break;
        }
    }
    if(foundIndex==-1)
    {
        if(!isRegular(path))
        {
            return false;
        }
        if(textures_.size()>=96)
        {
            UnloadTexture(textures_[0].texture);
            textures_.eraseAt(0);
        }
        try
        {
            OwnedImage original=load(path);
            Texture2D texture=LoadTextureFromImage(original.get());
            if(texture.id==0)
            {
                return false;
            }
            SetTextureFilter(texture, TEXTURE_FILTER_BILINEAR);
            TextureEntry entry;
            entry.path=path;
            entry.texture=texture;
            textures_.push_back(entry);
            foundIndex=textures_.size()-1;
        }
        catch(const RuleError&)
        {
            return false;
        }
    }
    Texture2D texture=textures_[foundIndex].texture;
    int side=texture.width<texture.height ? texture.width : texture.height;
    Rectangle src={static_cast<float>((texture.width-side)/2),
        static_cast<float>((texture.height-side)/2), static_cast<float>(side), static_cast<float>(side)};
    DrawTexturePro(texture, src, area, {}, 0, WHITE);
    return true;
}

void ImageStore::clear()
{
    if(IsWindowReady())
    {
        for(int i=0;i<textures_.size();i++)
        {
            UnloadTexture(textures_[i].texture);
        }
    }
    textures_.clear();
}
