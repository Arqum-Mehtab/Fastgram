#pragma once
#include "core/EventBus.h"
#include "core/Time.h"

enum class Destination
{
    Profile,
    Post,
    Chat
};

class Notification : public Serializable
{
public:
    virtual EventKind kind() const=0;
    virtual Destination destination() const=0;
    virtual const char* verb() const=0;
    virtual const char* symbol() const=0;
    Id id() const override
    {
        return id_;
    }
    Id actor() const
    {
        return actor_;
    }
    Id recipient() const
    {
        return recipient_;
    }
    Id post() const
    {
        return post_;
    }
    Id subject() const
    {
        return subject_;
    }
    Time time() const
    {
        return time_;
    }
    bool readAlready() const
    {
        return read_;
    }
    void markRead()
    {
        read_=true;
    }
    unsigned char tag() const override
    {
        return static_cast<unsigned char>(kind());
    }
    void initialize(Id id, const Event& event, Id receiver);
    void write(Writer& out) const override;
    void read(Reader& in) override;
private:
    Id id_=0;
    Id actor_=0;
    Id recipient_=0;
    Id post_=0;
    Id subject_=0;
    Time time_;
    bool read_=false;
};
