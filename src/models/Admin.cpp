#include "Admin.h"

AccountType Admin::type() const
{
    return AccountType::Admin;
}

const char* Admin::role() const
{
    return "Admin";
}

bool Admin::canNotice() const
{
    return true;
}

bool Admin::canDeletePost(Id) const
{
    return true;
}
