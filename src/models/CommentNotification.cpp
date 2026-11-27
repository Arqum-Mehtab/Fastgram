#include "CommentNotification.h"
namespace ftg {
EventKind CommentNotification::kind() const { return EventKind::Comment; }
Destination CommentNotification::destination() const { return Destination::Post; }
const char* CommentNotification::verb() const { return "commented on your post"; }
const char* CommentNotification::symbol() const { return ">"; }
}
