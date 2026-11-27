#include "StreakBadge.h"
namespace ftg {
const char* StreakBadge::name() const { return "Three-day streak"; }
bool StreakBadge::earned(const Streak& streak) const { return streak.best() >= 3; }
}
