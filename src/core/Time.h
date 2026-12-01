#pragma once
#include <cstdint>
#include <string>

class Time {
public:
     Time(std::int64_t initialSeconds = 0) : totalSeconds(initialSeconds) {}

    static Time now();

    std::int64_t seconds() const {
        return totalSeconds;
    }

    std::string label(Time relativeTime = now()) const;
    std::string dateTime() const;

    friend bool operator<(Time firstTime, Time secondTime) {
        return firstTime.totalSeconds < secondTime.totalSeconds;
    }

    friend bool operator==(Time firstTime, Time secondTime) {
        return firstTime.totalSeconds == secondTime.totalSeconds;
    }

    friend std::int64_t operator-(Time firstTime, Time secondTime) {
        return firstTime.totalSeconds - secondTime.totalSeconds;
    }

private:
    std::int64_t totalSeconds;
};