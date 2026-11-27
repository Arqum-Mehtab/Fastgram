#pragma once
#include "Account.h"
#include <memory>

namespace ftg {
class AccountFactory {
public:
    static std::unique_ptr<Account> make(AccountType type);
};
}
