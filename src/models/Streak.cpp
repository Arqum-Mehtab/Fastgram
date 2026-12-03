#include "Streak.h"
#include "core/Error.h"
#include "core/Reader.h"
#include "core/Writer.h"

void Streak::record(Time time)
{
    if(time.seconds()<0)
    {
        return;
    }
    unsigned int day=static_cast<unsigned int>(time.seconds()/86400);
    int pos=0;
    while(pos<days_.size() && days_[pos]<day)
    {
        pos++;
    }
    if(pos<days_.size() && days_[pos]==day)
    {
        return;
    }
    days_.insertAt(pos, day);
}

int Streak::current(Time now) const
{
    long long today=now.seconds()/86400;
    if(days_.empty() || static_cast<long long>(days_.back())<today-1)
    {
        return 0;
    }
    int length=1;
    int i=days_.size()-2;
    while(i>=0 && days_[i]+1==days_[i+1])
    {
        length++;
        i--;
    }
    return length;
}

int Streak::best() const
{
    int largest=0;
    int run=0;
    unsigned int previous=0xffffffffu;
    for(int i=0;i<days_.size();i++)
    {
        unsigned int day=days_[i];
        if(static_cast<unsigned long long>(previous)+1==day)
        {
            run++;
        }
        else
        {
            run=1;
        }
        if(run>largest)
        {
            largest=run;
        }
        previous=day;
    }
    return largest;
}

void Streak::write(Writer& out) const
{
    out.number(owner_);
    out.number(static_cast<unsigned int>(days_.size()));
    for(int i=0;i<days_.size();i++)
    {
        out.number(days_[i]);
    }
}

void Streak::read(Reader& in)
{
    owner_=in.number();
    if(owner_==0)
    {
        throw DataError("Invalid streak owner");
    }
    unsigned int count=in.count(200000);
    days_.clear();
    for(unsigned int i=0;i<count;i++)
    {
        unsigned int day=in.number();
        if(day>2932896 || days_.contains(day))
        {
            throw DataError("Invalid posting day");
        }
        int pos=0;
        while(pos<days_.size() && days_[pos]<day)
        {
            pos++;
        }
        days_.insertAt(pos, day);
    }
}
