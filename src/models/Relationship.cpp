#include "Relationship.h"
#include "core/Error.h"
#include "core/Reader.h"
#include "core/Writer.h"
namespace ftg {
void Relationship::write(Writer& out) const { out.number(from_); out.number(to_); }
void Relationship::read(Reader& in) {
    from_ = in.number(); to_ = in.number();
    if (!from_ || !to_ || from_ == to_) throw DataError("Invalid relationship");
}
}
