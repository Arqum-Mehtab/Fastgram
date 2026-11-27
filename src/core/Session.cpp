#include "Session.h"
#include "Error.h"
#include <algorithm>

namespace ftg {
void Session::open(Id account) {
    if (!account) throw RuleError("Invalid account");
    if (std::find(accounts_.begin(), accounts_.end(), account) == accounts_.end()) accounts_.push_back(account);
    active_ = account;
}
void Session::switchTo(Id account) {
    if (std::find(accounts_.begin(), accounts_.end(), account) == accounts_.end()) throw RuleError("Sign in to that account first.");
    active_ = account;
}
void Session::close(Id account) {
    accounts_.erase(std::remove(accounts_.begin(), accounts_.end(), account), accounts_.end());
    if (active_ == account) active_ = 0;
}
}
