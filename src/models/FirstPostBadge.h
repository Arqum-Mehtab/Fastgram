#pragma once
#include "Badge.h"
namespace ftg {
class FirstPostBadge final : public Badge {
public:
    const char* name() const override;
    bool earned(const Streak& streak) const override;
};
}
