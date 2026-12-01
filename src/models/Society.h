#pragma once
#include "Account.h"

class Society final : public Account {
public:
    AccountType type() const override;
    const char* role() const override;
    bool canNotice() const override;
};

