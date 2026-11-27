#pragma once
#include "Account.h"

namespace ftg {
class Student final : public Account {
public:
    AccountType type() const override;
    const char* role() const override;
};
}
