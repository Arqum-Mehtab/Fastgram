#include "FirstPostBadge.h"

const char* FirstPostBadge::name() const
{
    return "First post";
}

bool FirstPostBadge::earned(const Streak& streak) const
{
    return streak.best()>=1;
}
