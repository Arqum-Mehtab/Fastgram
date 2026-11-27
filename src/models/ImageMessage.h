#pragma once
#include "Message.h"
namespace ftg {
class ImageMessage final : public Message {
public:
    MessageKind kind() const override;
    std::string summary() const override;
    std::string_view image() const override { return value_; }
protected:
    void content(std::string_view data) override;
    std::string_view content() const override { return value_; }
private:
    std::string value_;
};
}
