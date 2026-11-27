#include "Screen.h"
#include <utility>

namespace ftg {
Screen::Screen(std::string title) : title_(std::move(title)) {}
}
