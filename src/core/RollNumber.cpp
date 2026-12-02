#include "RollNumber.h"
#include "Error.h"

std::string lower(const std::string& value)
{
    std::string result=value;
    for(int i=0;i<static_cast<int>(result.size());i++)
    {
        if(result[i]>='A' && result[i]<='Z')
        {
            result[i]=static_cast<char>(result[i]-'A'+'a');
        }
    }
    return result;
}

RollNumber::RollNumber(const std::string& value) : value_(lower(value))
{
    if(value_.size()!=8 || value_[0]<'a' || value_[0]>'z' || value_[3]!='-')
    {
        throw RuleError("Use a campus roll number such as i26-1234.");
    }
    int digits[6]={1,2,4,5,6,7};
    for(int k=0;k<6;k++)
    {
        int i=digits[k];
        if(value_[i]<'0' || value_[i]>'9')
        {
            throw RuleError("Use a campus roll number such as i26-1234.");
        }
    }
}
