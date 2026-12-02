#pragma once
#include "core/DynamicArray.h"
#include "core/Serializable.h"
#include "core/Time.h"

class Streak final : public Serializable
{
public:
    explicit Streak(Id owner=0) : owner_(owner) {}
    Id id() const override
    {
        return owner_;
    }
    unsigned char tag() const override
    {
        return 3;
    }
    void record(Time time);
    int current(Time now=Time::now()) const;
    int best() const;
    void write(Writer& out) const override;
    void read(Reader& in) override;
private:
    Id owner_;
    DynamicArray<unsigned int> days_;
};
