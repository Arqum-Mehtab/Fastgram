#include "ImageStore.h"
#include "core/Error.h"
#include "core/RollNumber.h"
#include <algorithm>
#include <chrono>
#include <fstream>
#include <memory>

namespace ftg {
namespace fs = std::filesystem;
namespace {
bool accepted(const fs::path& path) {
    const auto ext = lower(path.extension().u8string());
    return ext == ".png" || ext == ".jpg" || ext == ".jpeg" || ext == ".bmp";
}
}
ImageStore::ImageStore(fs::path data, fs::path resources) : data_(std::move(data)), resources_(std::move(resources)) {}
ImageStore::~ImageStore() { clear(); }
fs::path ImageStore::directory(ImageFolder folder) const {
    const auto root = data_ / "images";
    switch (folder) {
    case ImageFolder::Posts: return root / "posts";
    case ImageFolder::Avatars: return root / "avatars";
    case ImageFolder::Messages: return root / "messages";
    }
    throw RuleError("Unknown image folder.");
}
std::vector<fs::path> ImageStore::choices() const {
    std::vector<fs::path> result;
    for (const auto& dir : {resources_ / "images" / "art", data_ / "import"}) {
        if (!fs::is_directory(dir)) continue;
        for (const auto& entry : fs::directory_iterator(dir))
            if (entry.is_regular_file() && accepted(entry.path())) result.push_back(entry.path());
    }
    std::sort(result.begin(), result.end());
    return result;
}
OwnedImage ImageStore::load(const fs::path& path) {
    if (!accepted(path)) throw RuleError("Choose a PNG, JPEG or BMP image.");
    std::ifstream stream(path, std::ios::binary | std::ios::ate);
    const auto length = stream.tellg();
    if (length <= 0 || length > 32 * 1024 * 1024) throw RuleError("The image must be readable and smaller than 32 MB.");
    std::vector<unsigned char> bytes(static_cast<std::size_t>(length));
    stream.seekg(0);
    if (!stream.read(reinterpret_cast<char*>(bytes.data()), static_cast<std::streamsize>(bytes.size())))
        throw RuleError("The image could not be read.");
    auto ext = lower(path.extension().u8string());
    if (ext == ".jpeg") ext = ".jpg";
    OwnedImage image(LoadImageFromMemory(ext.c_str(), bytes.data(), static_cast<int>(bytes.size())));
    if (!image || image.get().width <= 0 || image.get().height <= 0)
        throw RuleError("Raylib could not decode that image.");
    if (image.get().width > 8192 || image.get().height > 8192)
        throw RuleError("The image must be at most 8192 pixels on either side.");
    return image;
}
OwnedImage ImageStore::square(const OwnedImage& source, float x, float y, float size, int maxSide) {
    if (!source || maxSide <= 0) throw RuleError("Choose an image first.");
    auto copy = source;
    auto& img = copy.get();
    const auto side = std::max(1, static_cast<int>(static_cast<float>(std::min(img.width, img.height)) * std::clamp(size, .05f, 1.f)));
    const auto left = static_cast<int>(static_cast<float>(img.width - side) * std::clamp(x, 0.f, 1.f));
    const auto top = static_cast<int>(static_cast<float>(img.height - side) * std::clamp(y, 0.f, 1.f));
    ImageCrop(&img, {static_cast<float>(left), static_cast<float>(top), static_cast<float>(side), static_cast<float>(side)});
    if (side > maxSide) ImageResize(&img, maxSide, maxSide);
    return copy;
}
std::string ImageStore::save(ImageFolder folder, const OwnedImage& data) {
    if (!data) throw RuleError("Choose an image first.");
    const auto dir = directory(folder);
    fs::create_directories(dir);
    const auto tick = std::chrono::steady_clock::now().time_since_epoch().count();
    std::string name;
    do { name = "img-" + std::to_string(tick) + "-" + std::to_string(++sequence_) + ".png"; }
    while (fs::exists(dir / name));
    int size = 0;
    std::unique_ptr<unsigned char, decltype(&MemFree)> png(ExportImageToMemory(data.get(), ".png", &size), MemFree);
    if (!png || size <= 0) throw DataError("Could not encode the managed image.");
    const auto staging = dir / (name + ".tmp");
    std::ofstream out(staging, std::ios::binary);
    out.write(reinterpret_cast<const char*>(png.get()), size);
    out.close();
    if (!out) throw DataError("Could not write the managed image.");
    fs::rename(staging, dir / name);
    return name;
}
bool ImageStore::draw(ImageFolder folder, std::string_view key, Rectangle area) {
    if (key.empty() || key.find_first_of("/\\:") != std::string_view::npos || key == "..") return false;
    const auto path = directory(folder) / fs::u8path(key);
    auto it = textures_.find(path);
    if (it == textures_.end()) {
        if (!fs::is_regular_file(path)) return false;
        if (textures_.size() >= 96) {
            UnloadTexture(textures_.begin()->second);
            textures_.erase(textures_.begin());
        }
        try {
            const auto original = load(path);
            const auto texture = LoadTextureFromImage(original.get());
            if (!texture.id) return false;
            SetTextureFilter(texture, TEXTURE_FILTER_BILINEAR);
            it = textures_.emplace(path, texture).first;
        } catch (const RuleError&) { return false; }
    }
    const auto texture = it->second;
    const auto side = std::min(texture.width, texture.height);
    DrawTexturePro(texture, {static_cast<float>((texture.width - side) / 2),
                   static_cast<float>((texture.height - side) / 2), static_cast<float>(side), static_cast<float>(side)}, area, {}, 0, WHITE);
    return true;
}
void ImageStore::clear() {
    if (IsWindowReady()) for (const auto& item : textures_) UnloadTexture(item.second);
    textures_.clear();
}
}
