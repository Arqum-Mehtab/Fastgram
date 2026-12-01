#pragma once
#include "Account.h"

class Bot final : public Account {
public:
    AccountType type() const override;
    const char* role() const override;
    bool allowsPasswordLogin() const override;
    std::string response(const std::string& prompt) const override;
};

