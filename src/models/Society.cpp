#include "Society.h"

namespace ftg {
AccountType Society::type() const { return AccountType::Society; }
const char* Society::role() const { return "Society"; }
bool Society::canNotice() const { return true; }
}
