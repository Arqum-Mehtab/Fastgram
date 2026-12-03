#include "ImageMessage.h"
#include "core/Error.h"

MessageKind ImageMessage::kind() const
{
    return MessageKind::Image;
}

std::string ImageMessage::summary() const
{
    return "[Photo]";
}

void ImageMessage::content(const std::string& data)
{
    if(data.size()<5 || data.size()>150 || data.find_first_of("/\\:\r\n")!=std::string::npos)
    {
        throw RuleError("Choose a managed image.");
    }
    value_=data;
}
