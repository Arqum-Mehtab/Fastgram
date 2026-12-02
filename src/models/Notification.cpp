#include "Notification.h"
#include "core/Error.h"
#include "core/Reader.h"
#include "core/Writer.h"

void Notification::initialize(Id id, const Event& event, Id receiver)
{
    if(id==0 || event.actor==0 || receiver==0 || event.actor==receiver)
    {
        throw RuleError("Invalid notification identity.");
    }
    id_=id;
    actor_=event.actor;
    recipient_=receiver;
    post_=event.post;
    subject_=event.subject;
    time_=Time::now();
}

void Notification::write(Writer& out) const
{
    out.number(id_);
    out.number(actor_);
    out.number(recipient_);
    out.number(post_);
    out.number(subject_);
    out.wide(static_cast<unsigned long long>(time_.seconds()));
    out.flag(read_);
}

void Notification::read(Reader& in)
{
    id_=in.number();
    actor_=in.number();
    recipient_=in.number();
    post_=in.number();
    subject_=in.number();
    unsigned long long seconds=in.wide();
    if(id_==0 || actor_==0 || recipient_==0 || actor_==recipient_ || seconds>253402300799ull ||
        (destination()==Destination::Post && post_==0))
    {
        throw DataError("Invalid notification record");
    }
    time_=Time(static_cast<long long>(seconds));
    read_=in.flag();
}
