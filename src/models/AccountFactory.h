#pragma once
#include "Account.h"

class AccountFactory
{
public:
    static Account* make(AccountType type);
};
