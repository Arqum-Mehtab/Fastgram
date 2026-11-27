#pragma once
#include "core/Theme.h"
#include <raylib.h>

namespace ftg {
Color paint(Tone tone);

class Widget {
public:
    virtual ~Widget() = default;
    virtual void draw() const = 0;
    virtual bool hit(Vector2 position) const;
    void allowInput(bool allowed) { allowed_ = allowed; }
protected:
    explicit Widget(Rectangle bounds) : bounds_(bounds) {}
    bool hovered() const;
    Rectangle bounds_;
private:
    bool allowed_ = true;
};
}
