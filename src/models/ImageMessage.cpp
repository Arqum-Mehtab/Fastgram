#include "ImageMessage.h"
#include "core/Error.h"
namespace ftg {
MessageKind ImageMessage::kind() const { return MessageKind::Image; }
std::string ImageMessage::summary() const { return "[Photo]"; }
void ImageMessage::content(std::string_view data) {
    if (data.size() < 5 || data.size() > 150 || data.find_first_of("/\\:\r\n") != std::string_view::npos)
        throw RuleError("Choose a managed image.");
    value_ = data;
}
}
