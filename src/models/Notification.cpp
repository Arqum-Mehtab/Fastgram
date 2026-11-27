#include "Notification.h"
#include "core/Error.h"
#include "core/Reader.h"
#include "core/Writer.h"
namespace ftg {
void Notification::initialize(Id id, const Event& event, Id receiver) {
    if (!id || !event.actor || !receiver || event.actor == receiver) throw RuleError("Invalid notification identity.");
    id_ = id; actor_ = event.actor; recipient_ = receiver; post_ = event.post; subject_ = event.subject;
    time_ = Time::now();
}
void Notification::write(Writer& out) const {
    out.number(id_); out.number(actor_); out.number(recipient_); out.number(post_); out.number(subject_);
    out.wide(static_cast<std::uint64_t>(time_.seconds())); out.flag(read_);
}
void Notification::read(Reader& in) {
    id_ = in.number(); actor_ = in.number(); recipient_ = in.number(); post_ = in.number(); subject_ = in.number();
    const auto seconds = in.wide();
    if (!id_ || !actor_ || !recipient_ || actor_ == recipient_ || seconds > 253402300799ull ||
        (destination() == Destination::Post && !post_)) throw DataError("Invalid notification record");
    time_ = Time(static_cast<std::int64_t>(seconds)); read_ = in.flag();
}
}
