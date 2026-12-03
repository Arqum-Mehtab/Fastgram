#pragma once
#include "Widget.h"
#include <string>

class Button : public Widget
{
public:
    Button(Rectangle bounds, const std::string& label, bool primary=false);
    void draw() const override;
    bool clicked() const;
private:
    std::string label_;
    bool primary_;
};
