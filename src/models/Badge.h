#pragma once
#include "Streak.h"
namespace ftg {
class Badge {
public:
    virtual ~Badge();
    virtual const char* name() const = 0;
    virtual bool earned(const Streak& streak) const = 0;
};
}
