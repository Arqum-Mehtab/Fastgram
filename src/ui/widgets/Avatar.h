#pragma once
#include "Widget.h"
#include <string>

namespace ftg {
class Avatar final : public Widget {
public:
    Avatar(Rectangle bounds, std::string display) : Widget(bounds), display_(std::move(display)) {}
    void draw() const override;
private:
    std::string display_;
};
}
