#pragma once
#include "Account.h"

class Student final : public Account {
public:
    AccountType type() const override;
    const char* role() const override;
};

