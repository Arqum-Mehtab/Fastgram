#include "Student.h"

AccountType Student::type() const
{
    return AccountType::Student;
}

const char* Student::role() const
{
    return "Student";
}
