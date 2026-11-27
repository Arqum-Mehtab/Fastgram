#include "TextPost.h"
namespace ftg {
PostType TextPost::type() const { return PostType::Text; }
const char* TextPost::kind() const { return "Text"; }
}
