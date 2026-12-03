#pragma once
#include "ScrollScreen.h"
#include "core/DynamicArray.h"
#include <string>

class PeopleScreen final : public ScrollScreen
{
public:
    PeopleScreen(UiContext& ui, const std::string& name, const DynamicArray<Id>& people);
private:
    void render(Page& page, ScreenManager& screens) override;
    std::string query_;
    DynamicArray<Id> people_;
};
