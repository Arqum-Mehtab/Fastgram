#pragma once
#include "Message.h"

class ImageMessage final : public Message
{
public:
    MessageKind kind() const override;
    std::string summary() const override;
    std::string image() const override
    {
        return value_;
    }
protected:
    void content(const std::string& data) override;
    const std::string& content() const override
    {
        return value_;
    }
private:
    std::string value_;
};
