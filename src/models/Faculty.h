#pragma once
#include "Account.h"

namespace ftg {
class Faculty final : public Account {
public:
    AccountType type() const override;
    const char* role() const override;
    bool canNotice() const override;
};
}
