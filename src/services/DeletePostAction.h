#pragma once
#include "core/Serializable.h"

class DeletePostAction
{
public:
    DeletePostAction(Id actor, double start) : actor_(actor), deadline_(start+5.) {}
    bool expired(double now) const
    {
        return now>=deadline_;
    }
    bool canUndo(Id actor, double now) const
    {
        return actor==actor_ && !expired(now);
    }
private:
    Id actor_;
    double deadline_;
};
