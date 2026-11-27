#include "Faculty.h"

namespace ftg {
AccountType Faculty::type() const { return AccountType::Faculty; }
const char* Faculty::role() const { return "Faculty"; }
bool Faculty::canNotice() const { return true; }
}
