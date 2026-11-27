#pragma once
#include "core/Serializable.h"
#include "core/Time.h"

namespace ftg {
enum class MessageKind : std::uint8_t { Text = 1, Image };
enum class Delivery : std::uint8_t { Sent, Delivered, Seen };
class Message : public Serializable {
public:
    virtual MessageKind kind() const = 0;
    virtual std::string summary() const = 0;
    virtual std::string_view text() const { return {}; }
    virtual std::string_view image() const { return {}; }
    std::uint8_t tag() const override { return static_cast<std::uint8_t>(kind()); }
    Id id() const override { return id_; }
    Id sender() const { return sender_; }
    Id recipient() const { return recipient_; }
    Id replyTo() const { return replyTo_; }
    Time time() const { return time_; }
    Delivery delivery() const { return delivery_; }
    const char* deliveryLabel() const;
    bool deliver();
    bool see();
    void initialize(Id id, Id sender, Id recipient, Id reply, std::string_view data);
    void write(Writer& out) const override;
    void read(Reader& in) override;
protected:
    virtual void content(std::string_view value) = 0;
    virtual std::string_view content() const = 0;
private:
    Id id_ = 0, sender_ = 0, recipient_ = 0, replyTo_ = 0;
    Time time_;
    Delivery delivery_ = Delivery::Sent;
};
}
