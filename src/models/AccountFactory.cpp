#include "AccountFactory.h"
#include "Student.h"
#include "Faculty.h"
#include "Society.h"
#include "Admin.h"
#include "Bot.h"
#include "core/Error.h"

namespace ftg {
std::unique_ptr<Account> AccountFactory::make(AccountType type) {
    switch (type) {
    case AccountType::Student: return std::make_unique<Student>();
    case AccountType::Faculty: return std::make_unique<Faculty>();
    case AccountType::Society: return std::make_unique<Society>();
    case AccountType::Admin: return std::make_unique<Admin>();
    case AccountType::Bot: return std::make_unique<Bot>();
    }
    throw DataError("Unknown account type tag");
}
}
