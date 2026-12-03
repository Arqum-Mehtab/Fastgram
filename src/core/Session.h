#pragma once
#include "DynamicArray.h"
#include "Serializable.h"

class Session
{
public:
    Id active() const
    {
        return active_;
    }
    const DynamicArray<Id>& accounts() const
    {
        return accounts_;
    }
    void open(Id account);
    void switchTo(Id account);
    void close(Id account);
private:
    Id active_=0;
    DynamicArray<Id> accounts_;
};
