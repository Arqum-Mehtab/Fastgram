#pragma once
#include "Widget.h"
namespace ftg {
class Slider final : public Widget {
public:
    Slider(Rectangle bounds, float value, float min, float max)
        : Widget(bounds), value_(value), min_(min), max_(max) {}
    void draw() const override;
    bool adjust(float& value) const;
private:
    float value_, min_, max_;
};
}
