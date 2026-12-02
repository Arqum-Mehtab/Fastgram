#pragma once
#include "OwnedImage.h"
#include "core/DynamicArray.h"
#include <string>

enum class ImageFolder
{
    Posts,
    Avatars,
    Messages
};

struct TextureEntry
{
    std::string path="";
    Texture2D texture{};
};

class ImageStore
{
public:
    ImageStore(const std::string& data, const std::string& resources);
    ~ImageStore();
    ImageStore(const ImageStore&)=delete;
    ImageStore& operator=(const ImageStore&)=delete;
    DynamicArray<std::string> choices() const;
    static OwnedImage load(const std::string& path);
    static OwnedImage square(const OwnedImage& source, float x, float y, float size, int maxSide);
    std::string save(ImageFolder folder, const OwnedImage& image);
    bool draw(ImageFolder folder, const std::string& key, Rectangle area);
    void clear();
private:
    std::string directory(ImageFolder folder) const;
    std::string data_;
    std::string resources_;
    DynamicArray<TextureEntry> textures_;
    unsigned int sequence_=0;
};
