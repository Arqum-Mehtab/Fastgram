#pragma once
#include "Badge.h"
namespace ftg {
class StreakBadge final : public Badge {
public:
    const char* name() const override;
    bool earned(const Streak& streak) const override;
};
}
