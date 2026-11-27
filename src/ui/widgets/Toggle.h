#pragma once
#include "Widget.h"

namespace ftg {
class Toggle final : public Widget {
public:
    Toggle(Rectangle bounds, bool on) : Widget(bounds), on_(on) {}
    void draw() const override;
    bool clicked() const { return hovered() && IsMouseButtonPressed(MOUSE_BUTTON_LEFT); }
private:
    bool on_;
};
}
