#include "TextMessage.h"
#include "core/Error.h"
#include "core/TextParser.h"

MessageKind TextMessage::kind() const
{
    return MessageKind::Text;
}

std::string TextMessage::summary() const
{
    return value_;
}

void TextMessage::content(const std::string& data)
{
    if(textLength(data)>600 || data.find_first_not_of(" \t\r\n")==std::string::npos)
    {
        throw RuleError("Enter a message with 1-600 characters.");
    }
    value_=data;
}
