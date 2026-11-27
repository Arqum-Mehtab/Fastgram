#pragma once
#include <cstdint>
#include <string>

namespace ftg {
class Time {
public:
    explicit Time(std::int64_t seconds = 0) : seconds_(seconds) {}
    static Time now();
    std::int64_t seconds() const { return seconds_; }
    std::string label(Time relativeTo = now()) const;
    std::string dateTime() const;
    friend bool operator<(Time a, Time b) { return a.seconds_ < b.seconds_; }
    friend bool operator==(Time a, Time b) { return a.seconds_ == b.seconds_; }
    friend std::int64_t operator-(Time a, Time b) { return a.seconds_ - b.seconds_; }
private:
    std::int64_t seconds_;
};
}
