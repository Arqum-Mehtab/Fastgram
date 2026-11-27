#include "TextMessage.h"
#include "core/Error.h"
#include "core/TextParser.h"
namespace ftg {
MessageKind TextMessage::kind() const { return MessageKind::Text; }
std::string TextMessage::summary() const { return value_; }
void TextMessage::content(std::string_view data) {
    if (textLength(data) > 600 || data.find_first_not_of(" \t\r\n") == std::string_view::npos)
        throw RuleError("Enter a message with 1-600 characters.");
    value_ = data;
}
}
