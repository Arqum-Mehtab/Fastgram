#pragma once
#include "Screen.h"
#include "ui/Page.h"
#include <string>

class ChatScreen final : public Screen
{
public:
    ChatScreen(UiContext& ui, Id peer);
private:
    void draw(Rectangle content, ScreenManager& screens) override;
    bool image(const std::string& path);
    static bool onPickImage(const std::string& path, void* context);
    void send();
    UiContext& ui_;
    Id peer_;
    Id latest_=0;
    std::string message_;
    ScrollView messages_{{}};
    ScrollView compose_{{}};
};
