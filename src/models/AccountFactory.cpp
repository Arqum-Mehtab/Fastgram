#include "AccountFactory.h"
#include "Student.h"
#include "Faculty.h"
#include "Society.h"
#include "Admin.h"
#include "Bot.h"
#include "core/Error.h"

Account* AccountFactory::make(AccountType type)
{
    switch(type)
    {
    case AccountType::Student:
        return new Student();
    case AccountType::Faculty:
        return new Faculty();
    case AccountType::Society:
        return new Society();
    case AccountType::Admin:
        return new Admin();
    case AccountType::Bot:
        return new Bot();
    }
    throw DataError("Unknown account type tag");
}
