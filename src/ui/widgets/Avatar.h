#pragma once
#include "Widget.h"
#include <string>

class Avatar final : public Widget
{
public:
    Avatar(Rectangle bounds, const std::string& display) : Widget(bounds), display_(display) {}
    void draw() const override;
private:
    std::string display_;
};
