#pragma once
#include "ScrollScreen.h"
namespace ftg {
class PeopleScreen final : public ScrollScreen {
public:
    PeopleScreen(UiContext& ui, std::string name, std::vector<Id> people);
private:
    void render(Page& page, ScreenManager& screens) override;
    std::string query_;
    std::vector<Id> people_;
};
}
