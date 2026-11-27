#pragma once
#include "Account.h"

namespace ftg {
class Bot final : public Account {
public:
    AccountType type() const override;
    const char* role() const override;
    bool allowsPasswordLogin() const override;
    std::string response(std::string_view prompt) const override;
};
}
