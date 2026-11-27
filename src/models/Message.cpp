#include "Message.h"
#include "core/Error.h"
#include "core/Reader.h"
#include "core/Writer.h"
namespace ftg {
const char* Message::deliveryLabel() const {
    switch (delivery_) {
    case Delivery::Sent: return "Sent";
    case Delivery::Delivered: return "Delivered";
    case Delivery::Seen: return "Seen";
    }
    return "";
}
bool Message::deliver() {
    if (delivery_ != Delivery::Sent) return false;
    delivery_ = Delivery::Delivered;
    return true;
}
bool Message::see() {
    deliver();
    if (delivery_ == Delivery::Seen) return false;
    delivery_ = Delivery::Seen;
    return true;
}
void Message::initialize(Id id, Id sender, Id recipient, Id reply, std::string_view data) {
    if (!id || !sender || !recipient || sender == recipient || reply >= id) throw RuleError("Invalid message identity.");
    id_ = id; sender_ = sender; recipient_ = recipient; replyTo_ = reply; time_ = Time::now();
    content(data);
}
void Message::write(Writer& out) const {
    out.number(id_); out.number(sender_); out.number(recipient_); out.number(replyTo_);
    out.wide(static_cast<std::uint64_t>(time_.seconds()));
    out.byte(static_cast<std::uint8_t>(delivery_)); out.text(content());
}
void Message::read(Reader& in) {
    const auto id = in.number(), sender = in.number(), recipient = in.number(), reply = in.number();
    const auto seconds = in.wide();
    const auto state = in.byte();
    if (seconds > 253402300799ull || state > 2) throw DataError("Invalid message time or delivery state");
    initialize(id, sender, recipient, reply, in.text(600 * 4));
    time_ = Time(static_cast<std::int64_t>(seconds));
    delivery_ = static_cast<Delivery>(state);
}
}
