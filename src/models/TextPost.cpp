#include "TextPost.h"

PostType TextPost::type() const { return PostType::POST_TEXT; }
const char* TextPost::kind() const { return "Text"; }

