#pragma once
#include "core/Serializable.h"
#include "core/Time.h"
#include <string>

enum class MessageKind : unsigned char
{
    Text=1,
    Image
};

enum class Delivery : unsigned char
{
    Sent,
    Delivered,
    Seen
};

class Message : public Serializable
{
public:
    virtual MessageKind kind() const=0;
    virtual std::string summary() const=0;
    virtual std::string text() const
    {
        return "";
    }
    virtual std::string image() const
    {
        return "";
    }
    unsigned char tag() const override
    {
        return static_cast<unsigned char>(kind());
    }
    Id id() const override
    {
        return id_;
    }
    Id sender() const
    {
        return sender_;
    }
    Id recipient() const
    {
        return recipient_;
    }
    Id replyTo() const
    {
        return replyTo_;
    }
    Time time() const
    {
        return time_;
    }
    Delivery delivery() const
    {
        return delivery_;
    }
    const char* deliveryLabel() const;
    bool deliver();
    bool see();
    void initialize(Id id, Id sender, Id recipient, Id reply, const std::string& data);
    void write(Writer& out) const override;
    void read(Reader& in) override;
protected:
    virtual void content(const std::string& value)=0;
    virtual const std::string& content() const=0;
private:
    Id id_=0;
    Id sender_=0;
    Id recipient_=0;
    Id replyTo_=0;
    Time time_;
    Delivery delivery_=Delivery::Sent;
};
