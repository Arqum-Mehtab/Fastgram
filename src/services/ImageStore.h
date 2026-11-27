#pragma once
#include "OwnedImage.h"
#include <filesystem>
#include <map>
#include <string>
#include <vector>

namespace ftg {
enum class ImageFolder { Posts, Avatars, Messages };

class ImageStore {
public:
    ImageStore(std::filesystem::path data, std::filesystem::path resources);
    ~ImageStore();
    ImageStore(const ImageStore&) = delete;
    ImageStore& operator=(const ImageStore&) = delete;
    std::vector<std::filesystem::path> choices() const;
    static OwnedImage load(const std::filesystem::path& path);
    static OwnedImage square(const OwnedImage& source, float x, float y, float size, int maxSide);
    std::string save(ImageFolder folder, const OwnedImage& image);
    bool draw(ImageFolder folder, std::string_view key, Rectangle area);
    void clear();
private:
    std::filesystem::path directory(ImageFolder folder) const;
    std::filesystem::path data_, resources_;
    std::map<std::filesystem::path, Texture2D> textures_;
    unsigned sequence_ = 0;
};
}
