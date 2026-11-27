#include "Time.h"
#include <chrono>
#include <ctime>
#include <iomanip>
#include <sstream>

namespace ftg {
namespace {
std::tm local(Time time) {
    const auto value = static_cast<std::time_t>(time.seconds());
    std::tm result{};
#ifdef _WIN32
    localtime_s(&result, &value);
#else
    localtime_r(&value, &result);
#endif
    return result;
}
}
Time Time::now() {
    using namespace std::chrono;
    return Time(duration_cast<std::chrono::seconds>(system_clock::now().time_since_epoch()).count());
}
std::string Time::label(Time relativeTo) const {
    const auto age = relativeTo - *this;
    if (age < 60) return "Just now";
    if (age < 3600) return std::to_string(age / 60) + " min ago";
    auto today = local(relativeTo);
    const auto date = local(*this);
    if (today.tm_year == date.tm_year && today.tm_yday == date.tm_yday)
        return std::to_string(age / 3600) + " hr ago";
    --today.tm_mday;
    std::mktime(&today);
    if (today.tm_year == date.tm_year && today.tm_yday == date.tm_yday) return "Yesterday";
    std::ostringstream result;
    result << date.tm_mday << std::put_time(&date, " %b");
    return result.str();
}
std::string Time::dateTime() const {
    const auto date = local(*this);
    std::ostringstream result;
    result << std::put_time(&date, "%Y-%m-%d %H:%M:%S");
    return result.str();
}
}
