#pragma once
#include "Serializable.h"
#include <vector>

namespace ftg {
class Session {
public:
    Id active() const { return active_; }
    const std::vector<Id>& accounts() const { return accounts_; }
    void open(Id account);
    void switchTo(Id account);
    void close(Id account);
private:
    Id active_ = 0;
    std::vector<Id> accounts_;
};
}
