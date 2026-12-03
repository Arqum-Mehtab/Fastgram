#pragma once
#include "ScrollScreen.h"
#include "core/DynamicArray.h"
#include "ui/ImageEditor.h"

class NewPostScreen final : public ScrollScreen
{
public:
    explicit NewPostScreen(UiContext& ui, Id group=0, PostType type=PostType::Text);
    ~NewPostScreen();
    NewPostScreen(const NewPostScreen&)=delete;
    NewPostScreen& operator=(const NewPostScreen&)=delete;
private:
    void render(Page& page, ScreenManager& screens) override;
    bool choose(const std::string& file);
    static bool onChooseImage(const std::string& file, void* context);
    void clearPictures();
    void publish(ScreenManager& screens);
    PostType type_;
    Id group_;
    std::string caption_;
    std::string title_;
    std::string place_;
    std::string options_[4];
    DynamicArray<ImageEditor*> pictures_;
    int selected_=0;
    bool found_=false;
};
