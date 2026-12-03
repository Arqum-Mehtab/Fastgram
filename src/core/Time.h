#pragma once
#include <string>

class Time
{
public:
    explicit Time(long long seconds=0) : seconds_(seconds) {}
    static Time now();
    long long seconds() const
    {
        return seconds_;
    }
    std::string label(Time relativeTo=now()) const;
    std::string dateTime() const;
    friend bool operator<(Time a, Time b)
    {
        return a.seconds_<b.seconds_;
    }
    friend bool operator==(Time a, Time b)
    {
        return a.seconds_==b.seconds_;
    }
    friend long long operator-(Time a, Time b)
    {
        return a.seconds_-b.seconds_;
    }
private:
    long long seconds_;
};
