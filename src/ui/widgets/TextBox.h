#pragma once
#include "Widget.h"
#include <string>
#include <vector>

namespace ftg {
class TextBox final : public Widget {
public:
    TextBox(Rectangle bounds, std::string& value, std::string placeholder,
            std::size_t limit, bool secret, bool focused);
    void draw() const override;
    void edit(const std::vector<int>& keys, bool& selected);
private:
    std::string& value_;
    std::string placeholder_;
    std::size_t limit_;
    bool secret_, focused_;
};
}
