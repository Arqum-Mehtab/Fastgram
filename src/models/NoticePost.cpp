#include "NoticePost.h"
namespace ftg {
PostType NoticePost::type() const { return PostType::Notice; }
const char* NoticePost::kind() const { return "Campus notice"; }
bool NoticePost::pinned() const { return true; }
}
