#pragma once
#include "Screen.h"
#include "ui/Page.h"
namespace ftg {
class ChatScreen final : public Screen {
public:
    ChatScreen(UiContext& ui, Id peer);
private:
    void draw(Rectangle content, ScreenManager& screens) override;
    bool image(const std::filesystem::path& path);
    void send();
    UiContext& ui_;
    Id peer_, latest_ = 0;
    std::string message_;
    ScrollView messages_{{}}, compose_{{}};
};
}
