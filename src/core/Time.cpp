#include "Time.h"
#include <ctime>

static std::tm localTimeStruct(Time time)
{
    std::time_t value=static_cast<std::time_t>(time.seconds());
    std::tm result{};
#ifdef _WIN32
    localtime_s(&result, &value);
#else
    localtime_r(&value, &result);
#endif
    return result;
}

static std::string twoDigits(int v)
{
    std::string s="";
    s+=static_cast<char>('0'+(v/10)%10);
    s+=static_cast<char>('0'+(v%10));
    return s;
}

Time Time::now()
{
    return Time(static_cast<long long>(std::time(nullptr)));
}

std::string Time::label(Time relativeTo) const
{
    long long age=relativeTo-*this;
    if(age<60)
    {
        return "Just now";
    }
    if(age<3600)
    {
        return std::to_string(age/60)+" min ago";
    }
    std::tm today=localTimeStruct(relativeTo);
    std::tm date=localTimeStruct(*this);
    if(today.tm_year==date.tm_year && today.tm_yday==date.tm_yday)
    {
        return std::to_string(age/3600)+" hr ago";
    }
    today.tm_mday--;
    std::mktime(&today);
    if(today.tm_year==date.tm_year && today.tm_yday==date.tm_yday)
    {
        return "Yesterday";
    }
    static const char* months[12]={"Jan","Feb","Mar","Apr","May","Jun","Jul","Aug","Sep","Oct","Nov","Dec"};
    int m=date.tm_mon;
    if(m<0 || m>11)
    {
        m=0;
    }
    return std::to_string(date.tm_mday)+" "+months[m];
}

std::string Time::dateTime() const
{
    std::tm date=localTimeStruct(*this);
    std::string out=std::to_string(date.tm_year+1900)+"-"+twoDigits(date.tm_mon+1)+"-"+twoDigits(date.tm_mday);
    out+=" "+twoDigits(date.tm_hour)+":"+twoDigits(date.tm_min)+":"+twoDigits(date.tm_sec);
    return out;
}
