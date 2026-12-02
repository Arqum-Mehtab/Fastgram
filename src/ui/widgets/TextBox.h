#pragma once
#include "Widget.h"
#include "core/DynamicArray.h"
#include <string>

class TextBox final : public Widget
{
public:
    TextBox(Rectangle bounds, std::string& value, const std::string& placeholder,
            std::size_t limit, bool secret, bool focused);
    void draw() const override;
    void edit(const DynamicArray<int>& keys, bool& selected);
private:
    std::string& value_;
    std::string placeholder_;
    std::size_t limit_;
    bool secret_;
    bool focused_;
};
