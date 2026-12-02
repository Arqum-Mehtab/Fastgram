#include "Session.h"
#include "Error.h"

void Session::open(Id account)
{
    if(account==0)
    {
        throw RuleError("Invalid account");
    }
    if(!accounts_.contains(account))
    {
        accounts_.push_back(account);
    }
    active_=account;
}

void Session::switchTo(Id account)
{
    if(!accounts_.contains(account))
    {
        throw RuleError("Sign in to that account first.");
    }
    active_=account;
}

void Session::close(Id account)
{
    int index=accounts_.findIndex(account);
    while(index!=-1)
    {
        accounts_.eraseAt(index);
        index=accounts_.findIndex(account);
    }
    if(active_==account)
    {
        active_=0;
    }
}
